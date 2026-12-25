#include "Bot.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

#include "Rules.h"

namespace SoftCardDeck::SaatAath {

namespace {

std::uint32_t makeSeed(std::optional<std::uint32_t> seed) {
	if (seed.has_value()) {
		return *seed;
	}
	std::random_device device;
	std::uint32_t value = device();
	value ^= static_cast<std::uint32_t>(device()) << 16;
	value ^= static_cast<std::uint32_t>(device()) << 8;
	return value;
}

int suitIndex(Suit suit) {
	switch (suit) {
		case Suit::HEARTS: return 0;
		case Suit::SPADES: return 1;
		case Suit::CLUBS: return 2;
		case Suit::DIAMONDS: return 3;
	}
	return 0;
}

bool isRevealMove(const Move &move, const PlayerObservation &obs) {
	if (move.source.kind != CardSource::Kind::Table) {
		return false;
	}
	if (move.source.stackIndex < 0 || move.source.stackIndex >= kStackCount) {
		return false;
	}
	return obs.ownTable[static_cast<std::size_t>(move.source.stackIndex)].hasCovered;
}

double followCost(const Move &move, const PlayerObservation &obs) {
	const Card *card = Rules::cardById(move.cardId);
	if (card == nullptr || !obs.trump.has_value()) {
		return 100.0;
	}
	double cost = static_cast<double>(Rules::rankStrength(*card, obs.specialSevens));
	if (Rules::isTrump(*card, *obs.trump, obs.specialSevens)) {
		cost += 7.0;
	}
	if (obs.specialSevens && Rules::isSpecialSeven(*card, true)) {
		cost += 14.0;
	}
	if (isRevealMove(move, obs)) {
		cost -= 1.0;
	}
	return cost;
}

bool cheaperMove(const Move &a, const Move &b, const PlayerObservation &obs) {
	const double costA = followCost(a, obs);
	const double costB = followCost(b, obs);
	if (std::abs(costA - costB) > 1e-9) {
		return costA < costB;
	}
	const bool revealA = isRevealMove(a, obs);
	const bool revealB = isRevealMove(b, obs);
	if (revealA != revealB) {
		return revealA;
	}
	if (a.source.kind != b.source.kind) {
		return a.source.kind == CardSource::Kind::Table;
	}
	return a.cardId < b.cardId;
}

std::vector<Card> unknownCards(const PlayerObservation &obs) {
	std::array<bool, 30> known{};
	auto mark = [&](CardId id) {
		if (id >= 0 && id < static_cast<int>(known.size())) {
			known[static_cast<std::size_t>(id)] = true;
		}
	};
	for (const Card &card : obs.hand) {
		mark(card.id);
	}
	for (const PublicStack &stack : obs.ownTable) {
		if (stack.top.has_value()) {
			mark(stack.top->id);
		}
	}
	for (const PublicStack &stack : obs.opponentTable) {
		if (stack.top.has_value()) {
			mark(stack.top->id);
		}
	}
	for (const PlayedTrick &trick : obs.history) {
		mark(trick.lead.card.id);
		mark(trick.follow.card.id);
	}
	if (obs.currentTrick.lead.has_value()) {
		mark(obs.currentTrick.lead->card.id);
	}
	if (obs.currentTrick.follow.has_value()) {
		mark(obs.currentTrick.follow->card.id);
	}
	for (const ExchangeRecord &record : obs.exchangeLog) {
		mark(record.taken.id);
		mark(record.returned.id);
	}
	if (obs.exchangePulledCard.has_value()) {
		mark(obs.exchangePulledCard->id);
	}
	if (obs.exchangeLastReturnedCard.has_value()) {
		mark(obs.exchangeLastReturnedCard->id);
	}

	std::vector<Card> unknown;
	for (const Card &card : Rules::fullDeck()) {
		if (!known[static_cast<std::size_t>(card.id)]) {
			unknown.push_back(card);
		}
	}
	return unknown;
}

int knownTrumpCount(const PlayerObservation &obs) {
	int count = 0;
	if (!obs.trump.has_value()) {
		return 0;
	}
	for (const Card &card : obs.hand) {
		if (Rules::isTrump(card, *obs.trump, obs.specialSevens)) {
			++count;
		}
	}
	for (const PublicStack &stack : obs.ownTable) {
		if (stack.top.has_value()
			&& Rules::isTrump(*stack.top, *obs.trump, obs.specialSevens)) {
			++count;
		}
	}
	return count;
}

double leadScore(const Move &move, const PlayerObservation &obs,
	const std::vector<Card> &unknown) {
	const Card *card = Rules::cardById(move.cardId);
	if (card == nullptr || !obs.trump.has_value()) {
		return -1000.0;
	}
	const Suit trump = *obs.trump;
	const bool special = obs.specialSevens;
	const int strength = Rules::rankStrength(*card, special);
	const bool trumpCard = Rules::isTrump(*card, trump, special);
	const Suit candidateSuit = Rules::effectiveSuit(*card, trump, special);

	int higherUnknown = 0;
	for (const Card &other : unknown) {
		if (Rules::effectiveSuit(other, trump, special) == candidateSuit
			&& Rules::rankStrength(other, special) > strength) {
			++higherUnknown;
		}
	}
	const bool master = higherUnknown == 0;

	bool visibleHigherSameSuit = false;
	bool visibleOpponentTrump = false;
	for (const PublicStack &stack : obs.opponentTable) {
		if (!stack.top.has_value()) {
			continue;
		}
		const Card &visible = *stack.top;
		if (Rules::effectiveSuit(visible, trump, special) == candidateSuit
			&& Rules::rankStrength(visible, special) > strength) {
			visibleHigherSameSuit = true;
		}
		if (!trumpCard && Rules::isTrump(visible, trump, special)) {
			visibleOpponentTrump = true;
		}
	}

	double score = static_cast<double>(strength) * 0.6;
	if (master) {
		score += trumpCard ? 12.0 : 7.0;
	}
	if (trumpCard) {
		if (knownTrumpCount(obs) >= 4) {
			score += 2.5;
		}
		if (!master) {
			score -= 1.0;
		}
		if (special && Rules::isSpecialSeven(*card, true)) {
			score -= 8.0;
		}
		score -= std::max(0, strength - 10) * 0.25;
	}
	else {
		score += 1.0;
	}
	if (visibleHigherSameSuit) {
		score -= 12.0;
	}
	else if (!trumpCard && visibleOpponentTrump) {
		score -= 4.0;
	}
	if (isRevealMove(move, obs)) {
		score += 1.0;
	}
	if (master) {
		const int remainingTricks = std::max(0, kTrickTotal - obs.completedTricks);
		score += std::max(0, 10 - remainingTricks) * 0.3;
	}
	return score;
}

bool betterLead(const Move &a, const Move &b, const PlayerObservation &obs,
	const std::vector<Card> &unknown) {
	const double scoreA = leadScore(a, obs, unknown);
	const double scoreB = leadScore(b, obs, unknown);
	if (std::abs(scoreA - scoreB) > 1e-9) {
		return scoreA > scoreB;
	}
	const bool revealA = isRevealMove(a, obs);
	const bool revealB = isRevealMove(b, obs);
	if (revealA != revealB) {
		return revealA;
	}
	if (a.source.kind != b.source.kind) {
		return a.source.kind == CardSource::Kind::Table;
	}
	return a.cardId < b.cardId;
}

double exchangeCardValue(const Card &card, const PlayerObservation &obs,
	const std::array<int, 4> &suitCounts) {
	double value = static_cast<double>(Rules::rankStrength(card, obs.specialSevens));
	if (obs.specialSevens && Rules::isSpecialSeven(card, true)) {
		value += 30.0;
	}
	value += 2.0 * static_cast<double>(suitCounts[static_cast<std::size_t>(suitIndex(card.suit))]);
	return value;
}

}

Bot::Bot(std::optional<std::uint32_t> seed, std::optional<Difficulty> difficultyOverride)
	: rng_(makeSeed(seed)), difficultyOverride_(difficultyOverride) {}

void Bot::reseed(std::optional<std::uint32_t> seed) {
	rng_.seed(makeSeed(seed));
}

void Bot::setDifficultyOverride(std::optional<Difficulty> difficultyOverride) {
	difficultyOverride_ = difficultyOverride;
}

Difficulty Bot::difficultyFor(const PlayerObservation &obs) const {
	return difficultyOverride_.value_or(obs.difficulty);
}

Suit Bot::chooseTrump(const PlayerObservation &obs) {
	const auto &suits = Rules::allSuits();
	if (difficultyFor(obs) == Difficulty::Easy) {
		std::uniform_int_distribution<std::size_t> distribution(0, suits.size() - 1);
		return suits[distribution(rng_)];
	}

	Suit bestSuit = suits[0];
	double bestScore = -std::numeric_limits<double>::infinity();
	for (Suit candidate : suits) {
		int count = 0;
		double rankContribution = 0.0;
		for (const Card &card : obs.hand) {
			if (obs.specialSevens && Rules::isSpecialSeven(card, true)) {
				continue;
			}
			if (card.suit == candidate) {
				++count;
				rankContribution +=
					(static_cast<double>(Rules::rankStrength(card, obs.specialSevens)) - 7.0) / 3.0;
			}
		}
		const double score = 3.0 * static_cast<double>(count) + rankContribution;
		if (score > bestScore + 1e-9) {
			bestScore = score;
			bestSuit = candidate;
		}
	}
	return bestSuit;
}

int Bot::chooseExchangePullSlot(const PlayerObservation &obs) {
	(void)obs;
	std::uniform_int_distribution<int> distribution(0, 4);
	return distribution(rng_);
}

CardId Bot::chooseExchangeReturn(const PlayerObservation &obs) {
	std::vector<Card> allowed;
	const CardId forbidden = obs.exchangePulledCard.has_value()
		? obs.exchangePulledCard->id : -1;
	for (const Card &card : obs.hand) {
		if (card.id != forbidden) {
			allowed.push_back(card);
		}
	}
	if (allowed.empty()) {
		return -1;
	}
	if (difficultyFor(obs) == Difficulty::Easy) {
		std::uniform_int_distribution<std::size_t> distribution(0, allowed.size() - 1);
		return allowed[distribution(rng_)].id;
	}

	std::array<int, 4> suitCounts{};
	for (const Card &card : obs.hand) {
		++suitCounts[static_cast<std::size_t>(suitIndex(card.suit))];
	}

	CardId bestId = allowed[0].id;
	double bestValue = std::numeric_limits<double>::infinity();
	for (const Card &card : allowed) {
		const double value = exchangeCardValue(card, obs, suitCounts);
		if (value < bestValue - 1e-9
			|| (std::abs(value - bestValue) <= 1e-9 && card.id < bestId)) {
			bestValue = value;
			bestId = card.id;
		}
	}
	return bestId;
}

Move Bot::chooseMove(const PlayerObservation &obs) {
	if (obs.legalMoves.empty()) {
		return Move{ obs.viewer, -1, CardSource{ CardSource::Kind::Hand, -1 } };
	}
	if (obs.legalMoves.size() == 1) {
		return obs.legalMoves.front();
	}
	if (difficultyFor(obs) == Difficulty::Easy) {
		std::uniform_int_distribution<std::size_t> distribution(0, obs.legalMoves.size() - 1);
		return obs.legalMoves[distribution(rng_)];
	}

	const bool following = obs.phase == Phase::AwaitFollow
		&& obs.currentTrick.lead.has_value() && obs.trump.has_value();
	if (following) {
		const TrickCard &lead = *obs.currentTrick.lead;
		std::vector<Move> winningMoves;
		std::vector<Move> losingMoves;
		for (const Move &move : obs.legalMoves) {
			const Card *card = Rules::cardById(move.cardId);
			if (card == nullptr) {
				continue;
			}
			const PlayerId winner = Rules::trickWinner(lead.card, lead.player,
				*card, obs.viewer, *obs.trump, obs.specialSevens);
			if (winner == obs.viewer) {
				winningMoves.push_back(move);
			}
			else {
				losingMoves.push_back(move);
			}
		}
		const std::vector<Move> &pool = winningMoves.empty() ? losingMoves : winningMoves;
		if (!pool.empty()) {
			Move best = pool.front();
			for (std::size_t i = 1; i < pool.size(); ++i) {
				if (cheaperMove(pool[i], best, obs)) {
					best = pool[i];
				}
			}
			return best;
		}
		return obs.legalMoves.front();
	}

	const std::vector<Card> unknown = unknownCards(obs);
	Move best = obs.legalMoves.front();
	for (std::size_t i = 1; i < obs.legalMoves.size(); ++i) {
		if (betterLead(obs.legalMoves[i], best, obs, unknown)) {
			best = obs.legalMoves[i];
		}
	}
	return best;
}

}
