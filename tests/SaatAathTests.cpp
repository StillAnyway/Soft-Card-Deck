#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <exception>
#include <functional>
#include <iostream>
#include <limits>
#include <optional>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "games/saat_aath/Bot.h"
#include "games/saat_aath/Game.h"
#include "games/saat_aath/Rules.h"

template <typename T>
std::ostream &operator<<(std::ostream &os, const std::optional<T> &value) {
	if (value.has_value()) {
		return os << *value;
	}
	return os << "nullopt";
}

using namespace SoftCardDeck::SaatAath;
using SoftCardDeck::Rank;
using SoftCardDeck::Suit;

namespace SoftCardDeck {
std::ostream &operator<<(std::ostream &os, Rank value) {
	return os << static_cast<int>(value);
}
std::ostream &operator<<(std::ostream &os, Suit value) {
	return os << static_cast<int>(value);
}
}

namespace SoftCardDeck::SaatAath {
std::ostream &operator<<(std::ostream &os, PlayerId value) {
	return os << static_cast<int>(value);
}
std::ostream &operator<<(std::ostream &os, Phase value) {
	return os << static_cast<int>(value);
}
std::ostream &operator<<(std::ostream &os, GameMode value) {
	return os << static_cast<int>(value);
}
std::ostream &operator<<(std::ostream &os, Difficulty value) {
	return os << static_cast<int>(value);
}
}

namespace {

struct Failure : std::runtime_error {
	explicit Failure(const std::string &message) : std::runtime_error(message) {}
};

long long gChecks = 0;

struct TestCase {
	const char *name;
	void (*fn)();
};

std::vector<TestCase> &registry() {
	static std::vector<TestCase> tests;
	return tests;
}

struct Registrar {
	Registrar(const char *name, void (*fn)()) {
		registry().push_back(TestCase{ name, fn });
	}
};

#define TEST(name) \
	static void name(); \
	static Registrar registrar_##name(#name, name); \
	static void name()

#define REQUIRE(cond) \
	do { \
		++gChecks; \
		if (!(cond)) { \
			throw Failure(std::string(__FILE__) + ":" + std::to_string(__LINE__) \
				+ ": REQUIRE failed: " #cond); \
		} \
	} while (false)

#define REQUIRE_EQ(actual, expected) \
	do { \
		++gChecks; \
		const auto actualValue = (actual); \
		const auto expectedValue = (expected); \
		if (!(actualValue == expectedValue)) { \
			std::ostringstream message; \
			message << __FILE__ << ":" << __LINE__ << ": REQUIRE_EQ failed: " \
				<< #actual << " (" << actualValue << ") != " \
				<< #expected << " (" << expectedValue << ")"; \
			throw Failure(message.str()); \
		} \
	} while (false)

template <typename T>
std::string joinInts(const std::vector<T> &values) {
	std::ostringstream out;
	out << "[";
	for (std::size_t i = 0; i < values.size(); ++i) {
		if (i != 0) {
			out << ",";
		}
		out << values[i];
	}
	out << "]";
	return out.str();
}

CardId cardIdOf(Rank rank, Suit suit) {
	for (const Card &card : Rules::fullDeck()) {
		if (card.rank == rank && card.suit == suit) {
			return card.id;
		}
	}
	throw Failure("Card not found in deck.");
}

const Card &cardOf(Rank rank, Suit suit) {
	const Card *card = Rules::cardById(cardIdOf(rank, suit));
	if (card == nullptr) {
		throw Failure("Card not found in deck.");
	}
	return *card;
}

GameConfig quickConfig(bool specialSevens = true) {
	GameConfig config;
	config.mode = GameMode::QuickGame;
	config.difficulty = Difficulty::Normal;
	config.specialSevens = specialSevens;
	config.exchangeEnabled = true;
	config.matchRounds = 4;
	return config;
}

GameConfig matchConfig(bool specialSevens = true, bool exchangeEnabled = true, int rounds = 4) {
	GameConfig config;
	config.mode = GameMode::Match;
	config.difficulty = Difficulty::Normal;
	config.specialSevens = specialSevens;
	config.exchangeEnabled = exchangeEnabled;
	config.matchRounds = rounds;
	return config;
}

struct FixtureBuilder {
	std::array<std::array<std::optional<CardId>, 5>, 2> hand;
	std::array<std::array<std::optional<CardId>, 5>, 2> top;
	std::array<std::array<std::optional<CardId>, 5>, 2> bottom;
	std::array<bool, 30> used{};
	bool filled = false;

	void mark(CardId id) {
		if (id < 0 || id >= static_cast<int>(used.size()) || Rules::cardById(id) == nullptr) {
			throw Failure("Invalid fixture card id.");
		}
		if (used[static_cast<std::size_t>(id)]) {
			throw Failure("Duplicate fixture card id.");
		}
		used[static_cast<std::size_t>(id)] = true;
	}

	void setHand(PlayerId player, int index, CardId id) {
		mark(id);
		hand[static_cast<std::size_t>(playerIndex(player))][static_cast<std::size_t>(index)] = id;
	}

	void setTop(PlayerId player, int index, CardId id) {
		mark(id);
		top[static_cast<std::size_t>(playerIndex(player))][static_cast<std::size_t>(index)] = id;
	}

	void setBottom(PlayerId player, int index, CardId id) {
		mark(id);
		bottom[static_cast<std::size_t>(playerIndex(player))][static_cast<std::size_t>(index)] = id;
	}

	CardId takeNext() {
		for (const Card &card : Rules::fullDeck()) {
			if (!used[static_cast<std::size_t>(card.id)]) {
				used[static_cast<std::size_t>(card.id)] = true;
				return card.id;
			}
		}
		throw Failure("Fixture has no remaining cards.");
	}

	void fill() {
		if (filled) {
			return;
		}
		for (int p = 0; p < kPlayerCount; ++p) {
			for (int i = 0; i < 5; ++i) {
				auto &slot = hand[static_cast<std::size_t>(p)][static_cast<std::size_t>(i)];
				if (!slot.has_value()) {
					slot = takeNext();
				}
			}
		}
		for (int p = 0; p < kPlayerCount; ++p) {
			for (int i = 0; i < 5; ++i) {
				auto &slot = top[static_cast<std::size_t>(p)][static_cast<std::size_t>(i)];
				if (!slot.has_value()) {
					slot = takeNext();
				}
			}
		}
		for (int p = 0; p < kPlayerCount; ++p) {
			for (int i = 0; i < 5; ++i) {
				auto &slot = bottom[static_cast<std::size_t>(p)][static_cast<std::size_t>(i)];
				if (!slot.has_value()) {
					slot = takeNext();
				}
			}
		}
		filled = true;
	}

	std::vector<CardId> deckOrder(PlayerId dealer) {
		fill();
		const PlayerId caller = otherPlayer(dealer);
		std::vector<CardId> order;
		order.reserve(30);
		for (int i = 0; i < 5; ++i) {
			order.push_back(*hand[static_cast<std::size_t>(playerIndex(caller))][static_cast<std::size_t>(i)]);
			order.push_back(*hand[static_cast<std::size_t>(playerIndex(dealer))][static_cast<std::size_t>(i)]);
		}
		for (int i = 0; i < 5; ++i) {
			order.push_back(*bottom[static_cast<std::size_t>(playerIndex(caller))][static_cast<std::size_t>(i)]);
			order.push_back(*bottom[static_cast<std::size_t>(playerIndex(dealer))][static_cast<std::size_t>(i)]);
		}
		for (int i = 0; i < 5; ++i) {
			order.push_back(*top[static_cast<std::size_t>(playerIndex(caller))][static_cast<std::size_t>(i)]);
			order.push_back(*top[static_cast<std::size_t>(playerIndex(dealer))][static_cast<std::size_t>(i)]);
		}
		return order;
	}
};

struct MoveSpec {
	char role;
	CardId cardId;
	char source;
	int stackIndex;
};

struct FixtureSpec {
	Suit trump;
	std::array<CardId, 5> dHand;
	std::array<CardId, 5> dTop;
	std::array<CardId, 5> dBottom;
	std::array<CardId, 5> cHand;
	std::array<CardId, 5> cTop;
	std::array<CardId, 5> cBottom;
	std::vector<MoveSpec> moves;
};

static const FixtureSpec fixtureDealer8 = {
	Suit::CLUBS,
	{24, 4, 20, 16, 15}, {13, 27, 5, 0, 29}, {28, 25, 19, 10, 17},
	{11, 1, 22, 3, 7}, {8, 14, 6, 26, 9}, {18, 23, 2, 21, 12},
	{
		{'C', 22, 'H', -1}, {'D', 20, 'H', -1}, {'D', 27, 'T', 1}, {'C', 26, 'T', 3},
		{'C', 1, 'H', -1}, {'D', 5, 'T', 2}, {'C', 3, 'H', -1}, {'D', 0, 'T', 3},
		{'D', 25, 'T', 1}, {'C', 6, 'T', 2}, {'D', 13, 'T', 0}, {'C', 11, 'H', -1},
		{'C', 9, 'T', 4}, {'D', 10, 'T', 3}, {'C', 21, 'T', 3}, {'D', 16, 'H', -1},
		{'D', 28, 'T', 0}, {'C', 7, 'H', -1}, {'C', 2, 'T', 2}, {'D', 4, 'H', -1},
		{'C', 12, 'T', 4}, {'D', 15, 'H', -1}, {'D', 29, 'T', 4}, {'C', 8, 'T', 0},
		{'D', 24, 'H', -1}, {'C', 18, 'T', 0}, {'C', 14, 'T', 1}, {'D', 19, 'T', 2},
		{'D', 17, 'T', 4}, {'C', 23, 'T', 1},
	}
};

static const FixtureSpec fixtureDealer10 = {
	Suit::CLUBS,
	{14, 20, 15, 1, 18}, {7, 8, 5, 2, 19}, {3, 26, 11, 22, 0},
	{23, 25, 29, 12, 13}, {28, 10, 16, 21, 24}, {6, 9, 4, 17, 27},
	{
		{'C', 23, 'H', -1}, {'D', 2, 'T', 3}, {'C', 29, 'H', -1}, {'D', 15, 'H', -1},
		{'D', 20, 'H', -1}, {'C', 16, 'T', 2}, {'C', 28, 'T', 0}, {'D', 22, 'T', 3},
		{'D', 14, 'H', -1}, {'C', 10, 'T', 1}, {'C', 6, 'T', 0}, {'D', 1, 'H', -1},
		{'D', 19, 'T', 4}, {'C', 21, 'T', 3}, {'D', 5, 'T', 2}, {'C', 4, 'T', 2},
		{'C', 13, 'H', -1}, {'D', 8, 'T', 1}, {'D', 26, 'T', 1}, {'C', 25, 'H', -1},
		{'C', 17, 'T', 3}, {'D', 7, 'T', 0}, {'D', 3, 'T', 0}, {'C', 24, 'T', 4},
		{'D', 0, 'T', 4}, {'C', 9, 'T', 1}, {'D', 11, 'T', 2}, {'C', 12, 'H', -1},
		{'D', 18, 'H', -1}, {'C', 27, 'T', 4},
	}
};

static const FixtureSpec fixtureDealer7 = {
	Suit::CLUBS,
	{17, 22, 5, 10, 21}, {12, 28, 24, 8, 14}, {13, 27, 16, 26, 6},
	{2, 18, 9, 7, 1}, {29, 23, 3, 0, 19}, {15, 25, 11, 20, 4},
	{
		{'C', 7, 'H', -1}, {'D', 21, 'H', -1}, {'C', 0, 'T', 3}, {'D', 5, 'H', -1},
		{'C', 20, 'T', 3}, {'D', 17, 'H', -1}, {'D', 12, 'T', 0}, {'C', 9, 'H', -1},
		{'C', 18, 'H', -1}, {'D', 22, 'H', -1}, {'C', 19, 'T', 4}, {'D', 8, 'T', 3},
		{'C', 23, 'T', 1}, {'D', 26, 'T', 3}, {'C', 25, 'T', 1}, {'D', 24, 'T', 2},
		{'D', 13, 'T', 0}, {'C', 1, 'H', -1}, {'D', 14, 'T', 4}, {'C', 2, 'H', -1},
		{'D', 10, 'H', -1}, {'C', 29, 'T', 0}, {'D', 28, 'T', 1}, {'C', 4, 'T', 4},
		{'D', 27, 'T', 1}, {'C', 3, 'T', 2}, {'D', 16, 'T', 2}, {'C', 15, 'T', 0},
		{'C', 11, 'T', 2}, {'D', 6, 'T', 4},
	}
};

static const FixtureSpec fixtureDealer15 = {
	Suit::CLUBS,
	{0, 19, 15, 21, 18}, {7, 1, 2, 10, 8}, {9, 22, 17, 20, 16},
	{4, 24, 26, 25, 11}, {27, 14, 13, 3, 29}, {6, 28, 23, 12, 5},
	{
		{'C', 4, 'H', -1}, {'D', 1, 'T', 1}, {'D', 0, 'H', -1}, {'C', 3, 'T', 3},
		{'D', 19, 'H', -1}, {'C', 13, 'T', 2}, {'D', 15, 'H', -1}, {'C', 27, 'T', 0},
		{'D', 21, 'H', -1}, {'C', 26, 'H', -1}, {'D', 18, 'H', -1}, {'C', 24, 'H', -1},
		{'D', 7, 'T', 0}, {'C', 14, 'T', 1}, {'D', 9, 'T', 0}, {'C', 12, 'T', 3},
		{'D', 22, 'T', 1}, {'C', 6, 'T', 0}, {'D', 2, 'T', 2}, {'C', 25, 'H', -1},
		{'D', 17, 'T', 2}, {'C', 28, 'T', 1}, {'D', 10, 'T', 3}, {'C', 11, 'H', -1},
		{'D', 20, 'T', 3}, {'C', 29, 'T', 4}, {'D', 8, 'T', 4}, {'C', 5, 'T', 4},
		{'D', 16, 'T', 4}, {'C', 23, 'T', 2},
	}
};

FixtureBuilder builderFromSpec(const FixtureSpec &spec, PlayerId dealer) {
	FixtureBuilder builder;
	const PlayerId caller = otherPlayer(dealer);
	const int d = playerIndex(dealer);
	const int c = playerIndex(caller);
	for (int i = 0; i < 5; ++i) {
		builder.setHand(dealer, i, spec.dHand[static_cast<std::size_t>(i)]);
		builder.setTop(dealer, i, spec.dTop[static_cast<std::size_t>(i)]);
		builder.setBottom(dealer, i, spec.dBottom[static_cast<std::size_t>(i)]);
		builder.setHand(caller, i, spec.cHand[static_cast<std::size_t>(i)]);
		builder.setTop(caller, i, spec.cTop[static_cast<std::size_t>(i)]);
		builder.setBottom(caller, i, spec.cBottom[static_cast<std::size_t>(i)]);
	}
	(void)d;
	(void)c;
	return builder;
}

std::vector<CardId> handIds(const PlayerObservation &obs) {
	std::vector<CardId> ids;
	for (const Card &card : obs.hand) {
		ids.push_back(card.id);
	}
	return ids;
}

bool containsCardId(const std::vector<Card> &cards, CardId id) {
	for (const Card &card : cards) {
		if (card.id == id) {
			return true;
		}
	}
	return false;
}

bool containsCardId(const std::vector<CardId> &cards, CardId id) {
	return std::find(cards.begin(), cards.end(), id) != cards.end();
}

bool containsMove(const std::vector<Move> &moves, const Move &move) {
	return std::find(moves.begin(), moves.end(), move) != moves.end();
}

bool containsMoveCard(const std::vector<Move> &moves, CardId id) {
	for (const Move &move : moves) {
		if (move.cardId == id) {
			return true;
		}
	}
	return false;
}

PlayerObservation startAndPlayFixture(Game &game, const FixtureSpec &spec,
	const GameConfig &config, PlayerId firstDealer, std::uint32_t seed = 4242) {
	FixtureBuilder builder = builderFromSpec(spec, firstDealer);
	Result start = game.startGameWithDeck(config, builder.deckOrder(firstDealer), firstDealer, seed);
	if (!start.ok) {
		throw Failure("Fixture start failed: " + start.error);
	}
	const PlayerId caller = otherPlayer(firstDealer);
	Result call = game.chooseTrump(caller, spec.trump);
	if (!call.ok) {
		throw Failure("Fixture trump call failed: " + call.error);
	}
	for (int trick = 0; trick < 15; ++trick) {
		const MoveSpec &leadSpec = spec.moves[static_cast<std::size_t>(trick * 2)];
		const MoveSpec &followSpec = spec.moves[static_cast<std::size_t>(trick * 2 + 1)];
		auto roleToPlayer = [&](char role) {
			return role == 'D' ? firstDealer : otherPlayer(firstDealer);
		};
		const PlayerId leadPlayer = roleToPlayer(leadSpec.role);
		const PlayerId followPlayer = roleToPlayer(followSpec.role);
		Move leadMove{ leadPlayer, leadSpec.cardId,
			CardSource{ leadSpec.source == 'H' ? CardSource::Kind::Hand : CardSource::Kind::Table,
				leadSpec.stackIndex } };
		Result leadResult = game.play(leadPlayer, leadMove);
		if (!leadResult.ok) {
			throw Failure("Fixture lead failed at trick " + std::to_string(trick + 1)
				+ ": " + leadResult.error);
		}
		Move followMove{ followPlayer, followSpec.cardId,
			CardSource{ followSpec.source == 'H' ? CardSource::Kind::Hand : CardSource::Kind::Table,
				followSpec.stackIndex } };
		Result followResult = game.play(followPlayer, followMove);
		if (!followResult.ok) {
			throw Failure("Fixture follow failed at trick " + std::to_string(trick + 1)
				+ ": " + followResult.error);
		}
		Result advanceResult = game.advanceAfterTrick();
		if (!advanceResult.ok) {
			throw Failure("Fixture advance failed at trick " + std::to_string(trick + 1)
				+ ": " + advanceResult.error);
		}
	}
	if (game.phase() != Phase::RoundOver) {
		throw Failure("Fixture did not finish at RoundOver.");
	}
	if (!game.checkInvariants()) {
		throw Failure("Fixture broke invariants.");
	}
	return game.observationFor(PlayerId::Human);
}

struct RandomAgent {
	std::mt19937 rng;

	explicit RandomAgent(std::uint32_t seed) : rng(seed) {}

	Suit chooseTrump(const PlayerObservation &) {
		std::uniform_int_distribution<std::size_t> distribution(0, Rules::allSuits().size() - 1);
		return Rules::allSuits()[distribution(rng)];
	}

	int chooseExchangePullSlot(const PlayerObservation &) {
		std::uniform_int_distribution<int> distribution(0, 4);
		return distribution(rng);
	}

	CardId chooseExchangeReturn(const PlayerObservation &obs) {
		std::vector<CardId> allowed;
		const CardId forbidden = obs.exchangePulledCard.has_value()
			? obs.exchangePulledCard->id : -1;
		for (const Card &card : obs.hand) {
			if (card.id != forbidden) {
				allowed.push_back(card.id);
			}
		}
		if (allowed.empty()) {
			return -1;
		}
		std::uniform_int_distribution<std::size_t> distribution(0, allowed.size() - 1);
		return allowed[distribution(rng)];
	}

	Move chooseMove(const PlayerObservation &obs) {
		if (obs.legalMoves.empty()) {
			return Move{ obs.viewer, -1, CardSource{ CardSource::Kind::Hand, -1 } };
		}
		std::uniform_int_distribution<std::size_t> distribution(0, obs.legalMoves.size() - 1);
		return obs.legalMoves[distribution(rng)];
	}
};

template <typename AgentHuman, typename AgentBot>
int driveRound(Game &game, AgentHuman &human, AgentBot &bot, const std::string &context,
	int maxSteps = 2000) {
	int steps = 0;
	int plays = 0;
	while (game.phase() != Phase::RoundOver && game.phase() != Phase::MatchOver) {
		if (++steps > maxSteps) {
			throw Failure(context + ": step limit exceeded");
		}
		std::string invariantError;
		if (!game.checkInvariants(&invariantError)) {
			throw Failure(context + ": invariant: " + invariantError);
		}
		const PlayerObservation info = game.observationFor(PlayerId::Human);
		Result result = Result::success();
		switch (info.phase) {
			case Phase::ChooseTrump: {
				const PlayerId actor = game.caller();
				const PlayerObservation obs = game.observationFor(actor);
				const Suit suit = actor == PlayerId::Human ? human.chooseTrump(obs) : bot.chooseTrump(obs);
				result = game.chooseTrump(actor, suit);
				break;
			}
			case Phase::ExchangePull: {
				if (!info.exchangeWinner.has_value()) {
					throw Failure(context + ": missing exchange winner");
				}
				const PlayerId actor = *info.exchangeWinner;
				const PlayerObservation obs = game.observationFor(actor);
				const int slot = actor == PlayerId::Human
					? human.chooseExchangePullSlot(obs) : bot.chooseExchangePullSlot(obs);
				result = game.pullCard(actor, slot);
				break;
			}
			case Phase::ExchangeReturn: {
				if (!info.exchangeWinner.has_value()) {
					throw Failure(context + ": missing exchange winner");
				}
				const PlayerId actor = *info.exchangeWinner;
				const PlayerObservation obs = game.observationFor(actor);
				const CardId cardId = actor == PlayerId::Human
					? human.chooseExchangeReturn(obs) : bot.chooseExchangeReturn(obs);
				result = game.returnCard(actor, cardId);
				break;
			}
			case Phase::AwaitLead:
			case Phase::AwaitFollow: {
				if (!info.currentActor.has_value()) {
					throw Failure(context + ": missing current actor");
				}
				const PlayerId actor = *info.currentActor;
				const PlayerObservation obs = game.observationFor(actor);
				const Move move = actor == PlayerId::Human
					? human.chooseMove(obs) : bot.chooseMove(obs);
				result = game.play(actor, move);
				if (result.ok) {
					++plays;
				}
				break;
			}
			case Phase::TrickComplete:
				result = game.advanceAfterTrick();
				break;
			default:
				throw Failure(context + ": unexpected phase during play");
		}
		if (!result.ok) {
			throw Failure(context + ": action failed: " + result.error);
		}
	}
	std::string invariantError;
	if (!game.checkInvariants(&invariantError)) {
		throw Failure(context + ": final invariant: " + invariantError);
	}
	if (game.phase() != Phase::RoundOver && game.phase() != Phase::MatchOver) {
		throw Failure(context + ": round did not finish");
	}
	if (plays != 30) {
		throw Failure(context + ": expected 30 cards played, got " + std::to_string(plays));
	}
	return plays;
}

std::vector<Move> followMovesAfterLead(CardId leadId, Suit trump,
	const std::vector<CardId> &followerAvailable, bool specialSevens = true) {
	if (followerAvailable.size() != 10) {
		throw Failure("Follow fixture requires 10 follower cards.");
	}
	FixtureBuilder builder;
	builder.setHand(PlayerId::Human, 0, leadId);
	for (int i = 0; i < 5; ++i) {
		builder.setHand(PlayerId::Bot, i, followerAvailable[static_cast<std::size_t>(i)]);
		builder.setTop(PlayerId::Bot, i, followerAvailable[static_cast<std::size_t>(5 + i)]);
	}
	Game game;
	FixtureBuilder complete = builder;
	const std::vector<CardId> order = complete.deckOrder(PlayerId::Bot);
	Result start = game.startGameWithDeck(quickConfig(specialSevens), order, PlayerId::Bot, 77);
	REQUIRE(start.ok);
	REQUIRE(game.chooseTrump(PlayerId::Human, trump).ok);
	REQUIRE(game.play(PlayerId::Human,
		Move{ PlayerId::Human, leadId, CardSource{ CardSource::Kind::Hand, -1 } }).ok);
	return game.legalMoves(PlayerId::Bot);
}

TEST(DeckConstruction) {
	const auto &deck = Rules::fullDeck();
	REQUIRE_EQ(deck.size(), static_cast<std::size_t>(30));
	std::set<CardId> ids;
	std::array<int, 13> rankCounts{};
	std::array<int, 4> suitCounts{};
	for (const Card &card : deck) {
		REQUIRE(ids.insert(card.id).second);
		REQUIRE(card.id >= 0 && card.id < 30);
		++rankCounts[static_cast<std::size_t>(card.rank)];
		++suitCounts[static_cast<std::size_t>(card.suit)];
		REQUIRE(Rules::cardById(card.id) != nullptr);
	}
	REQUIRE_EQ(rankCounts[static_cast<std::size_t>(Rank::ACE)], 4);
	REQUIRE_EQ(rankCounts[static_cast<std::size_t>(Rank::KING)], 4);
	REQUIRE_EQ(rankCounts[static_cast<std::size_t>(Rank::QUEEN)], 4);
	REQUIRE_EQ(rankCounts[static_cast<std::size_t>(Rank::JACK)], 4);
	REQUIRE_EQ(rankCounts[static_cast<std::size_t>(Rank::TEN)], 4);
	REQUIRE_EQ(rankCounts[static_cast<std::size_t>(Rank::NINE)], 4);
	REQUIRE_EQ(rankCounts[static_cast<std::size_t>(Rank::EIGHT)], 4);
	REQUIRE_EQ(rankCounts[static_cast<std::size_t>(Rank::SEVEN)], 2);
	for (int r = static_cast<int>(Rank::ACE); r <= static_cast<int>(Rank::SIX); ++r) {
		if (r >= static_cast<int>(Rank::TWO) && r <= static_cast<int>(Rank::SIX)) {
			REQUIRE_EQ(rankCounts[static_cast<std::size_t>(r)], 0);
		}
	}
	REQUIRE_EQ(suitCounts[static_cast<std::size_t>(Suit::HEARTS)], 8);
	REQUIRE_EQ(suitCounts[static_cast<std::size_t>(Suit::SPADES)], 8);
	REQUIRE_EQ(suitCounts[static_cast<std::size_t>(Suit::CLUBS)], 7);
	REQUIRE_EQ(suitCounts[static_cast<std::size_t>(Suit::DIAMONDS)], 7);
	REQUIRE(Rules::cardById(-1) == nullptr);
	for (const Card &card : deck) {
		if (card.rank == Rank::SEVEN) {
			REQUIRE(card.suit == Suit::HEARTS || card.suit == Suit::SPADES);
		}
		if (card.suit == Suit::CLUBS || card.suit == Suit::DIAMONDS) {
			REQUIRE(card.rank != Rank::SEVEN);
		}
	}
}

TEST(DealPhaseAndFullDeal) {
	Game game;
	GameConfig config = quickConfig();
	REQUIRE(game.startGame(config, 12345, PlayerId::Human).ok);
	REQUIRE(game.phase() == Phase::ChooseTrump);
	REQUIRE(!game.trump().has_value());
	REQUIRE_EQ(game.undealtCount(), 20);
	REQUIRE_EQ(game.dealer(), PlayerId::Human);
	REQUIRE_EQ(game.caller(), PlayerId::Bot);
	for (PlayerId viewer : { PlayerId::Human, PlayerId::Bot }) {
		PlayerObservation obs = game.observationFor(viewer);
		REQUIRE_EQ(obs.hand.size(), static_cast<std::size_t>(5));
		REQUIRE_EQ(obs.handCounts[0], 5);
		REQUIRE_EQ(obs.handCounts[1], 5);
		REQUIRE(!obs.trump.has_value());
		REQUIRE(!obs.exchangeWinner.has_value());
		for (int i = 0; i < 5; ++i) {
			REQUIRE(!obs.ownTable[static_cast<std::size_t>(i)].top.has_value());
			REQUIRE(!obs.ownTable[static_cast<std::size_t>(i)].hasCovered);
			REQUIRE(!obs.opponentTable[static_cast<std::size_t>(i)].top.has_value());
			REQUIRE(!obs.opponentTable[static_cast<std::size_t>(i)].hasCovered);
		}
		REQUIRE(obs.currentTrick.lead == std::nullopt);
		REQUIRE(obs.history.empty());
	}
	REQUIRE(game.checkInvariants());

	REQUIRE(game.chooseTrump(PlayerId::Bot, Suit::DIAMONDS).ok);
	REQUIRE(game.phase() == Phase::AwaitLead);
	REQUIRE_EQ(game.undealtCount(), 0);
	REQUIRE(game.trump().has_value());
	REQUIRE(*game.trump() == Suit::DIAMONDS);
	PlayerObservation botObs = game.observationFor(PlayerId::Bot);
	REQUIRE_EQ(botObs.hand.size(), static_cast<std::size_t>(5));
	REQUIRE_EQ(botObs.legalMoves.size(), static_cast<std::size_t>(10));
	REQUIRE_EQ(botObs.currentActor, PlayerId::Bot);
	REQUIRE_EQ(botObs.leader, PlayerId::Bot);
	for (int i = 0; i < 5; ++i) {
		REQUIRE(botObs.ownTable[static_cast<std::size_t>(i)].top.has_value());
		REQUIRE(botObs.ownTable[static_cast<std::size_t>(i)].hasCovered);
		REQUIRE(botObs.opponentTable[static_cast<std::size_t>(i)].top.has_value());
		REQUIRE(botObs.opponentTable[static_cast<std::size_t>(i)].hasCovered);
	}
	PlayerObservation humanObs = game.observationFor(PlayerId::Human);
	REQUIRE_EQ(humanObs.handCounts[0], 5);
	REQUIRE_EQ(humanObs.handCounts[1], 5);
	REQUIRE(humanObs.legalMoves.empty());
	REQUIRE(game.checkInvariants());
}

TEST(WrongCallerRejected) {
	Game game;
	REQUIRE(game.startGame(quickConfig(), 9, PlayerId::Human).ok);
	REQUIRE(game.caller() == PlayerId::Bot);
	const std::string before = game.debugStateString();
	Result result = game.chooseTrump(PlayerId::Human, Suit::HEARTS);
	REQUIRE(!result.ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(game.phase() == Phase::ChooseTrump);
	REQUIRE_EQ(game.undealtCount(), 20);
	REQUIRE(!game.trump().has_value());
	REQUIRE(game.checkInvariants());
	REQUIRE(game.chooseTrump(PlayerId::Bot, Suit::HEARTS).ok);
}

TEST(RuleRankingAndWinnerComparisons) {
	REQUIRE_EQ(Rules::rankStrength(cardOf(Rank::ACE, Suit::HEARTS), true), 14);
	REQUIRE_EQ(Rules::rankStrength(cardOf(Rank::KING, Suit::DIAMONDS), true), 13);
	REQUIRE_EQ(Rules::rankStrength(cardOf(Rank::SEVEN, Suit::HEARTS), true), 16);
	REQUIRE_EQ(Rules::rankStrength(cardOf(Rank::SEVEN, Suit::SPADES), true), 15);
	REQUIRE_EQ(Rules::rankStrength(cardOf(Rank::SEVEN, Suit::HEARTS), false), 7);
	REQUIRE_EQ(Rules::rankStrength(cardOf(Rank::SEVEN, Suit::SPADES), false), 7);
	REQUIRE(Rules::rankStrength(cardOf(Rank::SEVEN, Suit::HEARTS), true)
		> Rules::rankStrength(cardOf(Rank::ACE, Suit::HEARTS), true));

	REQUIRE_EQ(Rules::trickWinner(
		cardOf(Rank::ACE, Suit::DIAMONDS), PlayerId::Human,
		cardOf(Rank::KING, Suit::DIAMONDS), PlayerId::Bot,
		Suit::HEARTS, true), PlayerId::Human);
	REQUIRE_EQ(Rules::trickWinner(
		cardOf(Rank::ACE, Suit::SPADES), PlayerId::Human,
		cardOf(Rank::EIGHT, Suit::DIAMONDS), PlayerId::Bot,
		Suit::DIAMONDS, true), PlayerId::Bot);
	REQUIRE_EQ(Rules::trickWinner(
		cardOf(Rank::EIGHT, Suit::CLUBS), PlayerId::Human,
		cardOf(Rank::ACE, Suit::HEARTS), PlayerId::Bot,
		Suit::DIAMONDS, true), PlayerId::Human);
	REQUIRE_EQ(Rules::trickWinner(
		cardOf(Rank::SEVEN, Suit::SPADES), PlayerId::Human,
		cardOf(Rank::SEVEN, Suit::HEARTS), PlayerId::Bot,
		Suit::DIAMONDS, true), PlayerId::Bot);
	REQUIRE_EQ(Rules::trickWinner(
		cardOf(Rank::ACE, Suit::DIAMONDS), PlayerId::Human,
		cardOf(Rank::SEVEN, Suit::SPADES), PlayerId::Bot,
		Suit::DIAMONDS, true), PlayerId::Bot);
	REQUIRE_EQ(Rules::trickWinner(
		cardOf(Rank::ACE, Suit::HEARTS), PlayerId::Human,
		cardOf(Rank::SEVEN, Suit::HEARTS), PlayerId::Bot,
		Suit::CLUBS, false), PlayerId::Human);

	for (Suit trump : Rules::allSuits()) {
		for (const Card &a : Rules::fullDeck()) {
			REQUIRE_EQ(Rules::isTrump(a, trump, true),
				Rules::effectiveSuit(a, trump, true) == trump);
			for (const Card &b : Rules::fullDeck()) {
				if (a.id == b.id) {
					continue;
				}
				if (Rules::effectiveSuit(a, trump, true)
					== Rules::effectiveSuit(b, trump, true)) {
					const PlayerId lead = PlayerId::Human;
					const PlayerId follow = PlayerId::Bot;
					const PlayerId expected =
						Rules::rankStrength(b, true) > Rules::rankStrength(a, true)
						? follow : lead;
					REQUIRE_EQ(Rules::trickWinner(a, lead, b, follow, trump, true), expected);
				}
			}
		}
	}
	for (Suit trump : Rules::allSuits()) {
		for (const Card &offSuit : Rules::fullDeck()) {
			if (Rules::isTrump(offSuit, trump, true)) {
				continue;
			}
			for (const Card &trumpCard : Rules::fullDeck()) {
				if (!Rules::isTrump(trumpCard, trump, true)) {
					continue;
				}
				REQUIRE_EQ(Rules::trickWinner(offSuit, PlayerId::Human,
					trumpCard, PlayerId::Bot, trump, true), PlayerId::Bot);
				REQUIRE_EQ(Rules::trickWinner(trumpCard, PlayerId::Human,
					offSuit, PlayerId::Bot, trump, true), PlayerId::Human);
			}
		}
	}
}

TEST(FollowLegalityCases) {
	const CardId as = cardIdOf(Rank::ACE, Suit::SPADES);
	const CardId ks = cardIdOf(Rank::KING, Suit::SPADES);
	const CardId sevenS = cardIdOf(Rank::SEVEN, Suit::SPADES);
	const CardId eightS = cardIdOf(Rank::EIGHT, Suit::SPADES);
	const CardId eightC = cardIdOf(Rank::EIGHT, Suit::CLUBS);
	const CardId eightD = cardIdOf(Rank::EIGHT, Suit::DIAMONDS);
	const CardId sevenH = cardIdOf(Rank::SEVEN, Suit::HEARTS);
	const CardId ah = cardIdOf(Rank::ACE, Suit::HEARTS);
	const CardId kh = cardIdOf(Rank::KING, Suit::HEARTS);
	const CardId qh = cardIdOf(Rank::QUEEN, Suit::HEARTS);
	const CardId ac = cardIdOf(Rank::ACE, Suit::CLUBS);
	const CardId kc = cardIdOf(Rank::KING, Suit::CLUBS);
	const CardId qc = cardIdOf(Rank::QUEEN, Suit::CLUBS);
	const CardId ad = cardIdOf(Rank::ACE, Suit::DIAMONDS);
	const CardId kd = cardIdOf(Rank::KING, Suit::DIAMONDS);
	const CardId qd = cardIdOf(Rank::QUEEN, Suit::DIAMONDS);
	const CardId jd = cardIdOf(Rank::JACK, Suit::DIAMONDS);

	{
		std::vector<Move> moves = followMovesAfterLead(as, Suit::DIAMONDS,
			{ eightS, sevenH, ah, kh, ac, kc, ad, kd, qd, jd });
		REQUIRE_EQ(moves.size(), static_cast<std::size_t>(1));
		REQUIRE_EQ(moves.front().cardId, eightS);
		REQUIRE(moves.front().source.kind == CardSource::Kind::Hand);
	}
	{
		std::vector<Move> moves = followMovesAfterLead(as, Suit::DIAMONDS,
			{ sevenH, ah, kh, ac, kc, eightS, ad, kd, qd, jd });
		REQUIRE_EQ(moves.size(), static_cast<std::size_t>(1));
		REQUIRE_EQ(moves.front().cardId, eightS);
		REQUIRE(moves.front().source.kind == CardSource::Kind::Table);
		REQUIRE_EQ(moves.front().source.stackIndex, 0);
	}
	{
		FixtureBuilder builder;
		builder.setHand(PlayerId::Human, 0, as);
		const std::vector<CardId> available = {
			sevenS, sevenH, ah, kh, ac, kc, ad, kd, qd, jd
		};
		for (int i = 0; i < 5; ++i) {
			builder.setHand(PlayerId::Bot, i, available[static_cast<std::size_t>(i)]);
			builder.setTop(PlayerId::Bot, i, available[static_cast<std::size_t>(5 + i)]);
		}
		builder.setBottom(PlayerId::Bot, 0, eightS);
		Game game;
		REQUIRE(game.startGameWithDeck(quickConfig(), builder.deckOrder(PlayerId::Bot),
			PlayerId::Bot, 5).ok);
		REQUIRE(game.chooseTrump(PlayerId::Human, Suit::DIAMONDS).ok);
		REQUIRE(game.play(PlayerId::Human,
			Move{ PlayerId::Human, as, CardSource{ CardSource::Kind::Hand, -1 } }).ok);
		std::vector<Move> moves = game.legalMoves(PlayerId::Bot);
		REQUIRE_EQ(moves.size(), static_cast<std::size_t>(10));
		REQUIRE(!containsMoveCard(moves, eightS));
	}
	{
		std::vector<Move> moves = followMovesAfterLead(as, Suit::DIAMONDS,
			{ ks, eightS, sevenH, ah, kh, ac, kc, ad, kd, qd });
		REQUIRE_EQ(moves.size(), static_cast<std::size_t>(2));
		REQUIRE(containsMoveCard(moves, ks));
		REQUIRE(containsMoveCard(moves, eightS));
	}
	{
		std::vector<Move> moves = followMovesAfterLead(eightS, Suit::DIAMONDS,
			{ ks, sevenS, sevenH, ah, kh, ac, kc, ad, kd, qd }, false);
		REQUIRE_EQ(moves.size(), static_cast<std::size_t>(2));
		REQUIRE(containsMoveCard(moves, ks));
		REQUIRE(containsMoveCard(moves, sevenS));
	}
	{
		std::vector<Move> moves = followMovesAfterLead(as, Suit::DIAMONDS,
			{ eightD, eightC, ah, kh, qh, ac, kc, qc, ad, kd });
		REQUIRE_EQ(moves.size(), static_cast<std::size_t>(10));
		REQUIRE(containsMoveCard(moves, eightD));
		REQUIRE(containsMoveCard(moves, eightC));
	}
	{
		std::vector<Move> moves = followMovesAfterLead(sevenH, Suit::CLUBS,
			{ eightC, ah, kh, qh, as, ks, ad, kd, qd, jd });
		REQUIRE_EQ(moves.size(), static_cast<std::size_t>(1));
		REQUIRE_EQ(moves.front().cardId, eightC);
	}
	{
		const CardId nineC = cardIdOf(Rank::NINE, Suit::CLUBS);
		std::vector<Move> moves = followMovesAfterLead(as, Suit::CLUBS,
			{ sevenS, ah, kh, ac, kc, ad, kd, qd, eightC, nineC });
		REQUIRE_EQ(moves.size(), static_cast<std::size_t>(10));
		REQUIRE(containsMoveCard(moves, sevenS));
	}
}

bool observationContainsCardId(const PlayerObservation &obs, CardId id) {
	if (containsCardId(obs.hand, id)) {
		return true;
	}
	for (const PublicStack &stack : obs.ownTable) {
		if (stack.top.has_value() && stack.top->id == id) {
			return true;
		}
	}
	for (const PublicStack &stack : obs.opponentTable) {
		if (stack.top.has_value() && stack.top->id == id) {
			return true;
		}
	}
	if (obs.currentTrick.lead.has_value() && obs.currentTrick.lead->card.id == id) {
		return true;
	}
	if (obs.currentTrick.follow.has_value() && obs.currentTrick.follow->card.id == id) {
		return true;
	}
	for (const PlayedTrick &trick : obs.history) {
		if (trick.lead.card.id == id || trick.follow.card.id == id) {
			return true;
		}
	}
	if (obs.exchangePulledCard.has_value() && obs.exchangePulledCard->id == id) {
		return true;
	}
	if (obs.exchangeLastReturnedCard.has_value() && obs.exchangeLastReturnedCard->id == id) {
		return true;
	}
	for (const ExchangeRecord &record : obs.exchangeLog) {
		if (record.taken.id == id || record.returned.id == id) {
			return true;
		}
	}
	return containsMoveCard(obs.legalMoves, id);
}

TEST(RevealTimingAndPendingRevealRedaction) {
	const CardId ac = cardIdOf(Rank::ACE, Suit::CLUBS);
	const CardId kc = cardIdOf(Rank::KING, Suit::CLUBS);
	const CardId eightC = cardIdOf(Rank::EIGHT, Suit::CLUBS);
	const CardId ah = cardIdOf(Rank::ACE, Suit::HEARTS);
	const CardId kh = cardIdOf(Rank::KING, Suit::HEARTS);
	const CardId qh = cardIdOf(Rank::QUEEN, Suit::HEARTS);
	const CardId jh = cardIdOf(Rank::JACK, Suit::HEARTS);
	const CardId ad = cardIdOf(Rank::ACE, Suit::DIAMONDS);
	const CardId kd = cardIdOf(Rank::KING, Suit::DIAMONDS);
	const CardId qd = cardIdOf(Rank::QUEEN, Suit::DIAMONDS);
	const CardId jd = cardIdOf(Rank::JACK, Suit::DIAMONDS);
	const CardId tenD = cardIdOf(Rank::TEN, Suit::DIAMONDS);

	FixtureBuilder builder;
	builder.setTop(PlayerId::Human, 0, ac);
	builder.setBottom(PlayerId::Human, 0, kc);
	builder.setHand(PlayerId::Bot, 0, eightC);
	builder.setHand(PlayerId::Bot, 1, ah);
	builder.setHand(PlayerId::Bot, 2, kh);
	builder.setHand(PlayerId::Bot, 3, qh);
	builder.setHand(PlayerId::Bot, 4, jh);
	builder.setTop(PlayerId::Bot, 0, ad);
	builder.setTop(PlayerId::Bot, 1, kd);
	builder.setTop(PlayerId::Bot, 2, qd);
	builder.setTop(PlayerId::Bot, 3, jd);
	builder.setTop(PlayerId::Bot, 4, tenD);
	Game game;
	REQUIRE(game.startGameWithDeck(quickConfig(), builder.deckOrder(PlayerId::Bot),
		PlayerId::Bot, 101).ok);
	REQUIRE(game.chooseTrump(PlayerId::Human, Suit::DIAMONDS).ok);
	REQUIRE(game.checkInvariants());

	PlayerObservation humanObs = game.observationFor(PlayerId::Human);
	PlayerObservation botObs = game.observationFor(PlayerId::Bot);
	REQUIRE(humanObs.ownTable[0].top.has_value());
	REQUIRE_EQ(humanObs.ownTable[0].top->id, ac);
	REQUIRE(humanObs.ownTable[0].hasCovered);
	REQUIRE(!observationContainsCardId(humanObs, kc));
	REQUIRE(!observationContainsCardId(botObs, kc));
	REQUIRE_EQ(botObs.opponentTable[0].top->id, ac);
	REQUIRE(botObs.opponentTable[0].hasCovered);

	REQUIRE(game.play(PlayerId::Human,
		Move{ PlayerId::Human, ac, CardSource{ CardSource::Kind::Table, 0 } }).ok);
	humanObs = game.observationFor(PlayerId::Human);
	botObs = game.observationFor(PlayerId::Bot);
	REQUIRE(humanObs.phase == Phase::AwaitFollow);
	REQUIRE(!humanObs.ownTable[0].top.has_value());
	REQUIRE(humanObs.ownTable[0].hasCovered);
	REQUIRE(!botObs.opponentTable[0].top.has_value());
	REQUIRE(botObs.opponentTable[0].hasCovered);
	REQUIRE(!observationContainsCardId(humanObs, kc));
	REQUIRE(!observationContainsCardId(botObs, kc));
	std::vector<Move> botMoves = game.legalMoves(PlayerId::Bot);
	REQUIRE_EQ(botMoves.size(), static_cast<std::size_t>(1));
	REQUIRE_EQ(botMoves.front().cardId, eightC);
	REQUIRE(game.play(PlayerId::Bot, botMoves.front()).ok);
	PlayerObservation completeHuman = game.observationFor(PlayerId::Human);
	PlayerObservation completeBot = game.observationFor(PlayerId::Bot);
	REQUIRE(completeHuman.phase == Phase::TrickComplete);
	REQUIRE(completeHuman.currentTrick.complete());
	REQUIRE(!completeHuman.ownTable[0].top.has_value());
	REQUIRE(completeHuman.ownTable[0].hasCovered);
	REQUIRE(!observationContainsCardId(completeHuman, kc));
	REQUIRE(!observationContainsCardId(completeBot, kc));
	REQUIRE(completeHuman.history.empty());
	REQUIRE(completeHuman.tricksWon[playerIndex(PlayerId::Human)] == 1);
	REQUIRE_EQ(Rules::trickWinner(*completeHuman.currentTrick.lead,
		*completeHuman.currentTrick.follow, Suit::DIAMONDS, true), PlayerId::Human);
	REQUIRE(game.advanceAfterTrick().ok);
	REQUIRE(game.phase() == Phase::AwaitLead);
	humanObs = game.observationFor(PlayerId::Human);
	botObs = game.observationFor(PlayerId::Bot);
	REQUIRE(humanObs.ownTable[0].top.has_value());
	REQUIRE_EQ(humanObs.ownTable[0].top->id, kc);
	REQUIRE(!humanObs.ownTable[0].hasCovered);
	REQUIRE(botObs.opponentTable[0].top.has_value());
	REQUIRE_EQ(botObs.opponentTable[0].top->id, kc);
	REQUIRE_EQ(humanObs.history.size(), static_cast<std::size_t>(1));
	REQUIRE(containsMove(game.legalMoves(PlayerId::Human),
		Move{ PlayerId::Human, kc, CardSource{ CardSource::Kind::Table, 0 } }));
	REQUIRE(game.checkInvariants());
}

TEST(FinalStackRemoval) {
	const CardId ac = cardIdOf(Rank::ACE, Suit::CLUBS);
	const CardId kc = cardIdOf(Rank::KING, Suit::CLUBS);
	const CardId eightC = cardIdOf(Rank::EIGHT, Suit::CLUBS);
	const CardId nineC = cardIdOf(Rank::NINE, Suit::CLUBS);
	const CardId ah = cardIdOf(Rank::ACE, Suit::HEARTS);
	const CardId kh = cardIdOf(Rank::KING, Suit::HEARTS);
	const CardId qh = cardIdOf(Rank::QUEEN, Suit::HEARTS);
	const CardId ad = cardIdOf(Rank::ACE, Suit::DIAMONDS);
	const CardId kd = cardIdOf(Rank::KING, Suit::DIAMONDS);
	const CardId qd = cardIdOf(Rank::QUEEN, Suit::DIAMONDS);
	const CardId jd = cardIdOf(Rank::JACK, Suit::DIAMONDS);
	const CardId tenD = cardIdOf(Rank::TEN, Suit::DIAMONDS);

	FixtureBuilder builder;
	builder.setTop(PlayerId::Human, 0, ac);
	builder.setBottom(PlayerId::Human, 0, kc);
	builder.setHand(PlayerId::Bot, 0, eightC);
	builder.setHand(PlayerId::Bot, 1, nineC);
	builder.setHand(PlayerId::Bot, 2, ah);
	builder.setHand(PlayerId::Bot, 3, kh);
	builder.setHand(PlayerId::Bot, 4, qh);
	builder.setTop(PlayerId::Bot, 0, ad);
	builder.setTop(PlayerId::Bot, 1, kd);
	builder.setTop(PlayerId::Bot, 2, qd);
	builder.setTop(PlayerId::Bot, 3, jd);
	builder.setTop(PlayerId::Bot, 4, tenD);
	Game game;
	REQUIRE(game.startGameWithDeck(quickConfig(), builder.deckOrder(PlayerId::Bot),
		PlayerId::Bot, 202).ok);
	REQUIRE(game.chooseTrump(PlayerId::Human, Suit::DIAMONDS).ok);
	REQUIRE(game.play(PlayerId::Human,
		Move{ PlayerId::Human, ac, CardSource{ CardSource::Kind::Table, 0 } }).ok);
	REQUIRE(game.play(PlayerId::Bot,
		Move{ PlayerId::Bot, eightC, CardSource{ CardSource::Kind::Hand, -1 } }).ok);
	REQUIRE(game.advanceAfterTrick().ok);
	REQUIRE(game.phase() == Phase::AwaitLead);
	PlayerObservation obs = game.observationFor(PlayerId::Human);
	REQUIRE(obs.ownTable[0].top.has_value());
	REQUIRE_EQ(obs.ownTable[0].top->id, kc);
	REQUIRE(!obs.ownTable[0].hasCovered);
	REQUIRE(game.play(PlayerId::Human,
		Move{ PlayerId::Human, kc, CardSource{ CardSource::Kind::Table, 0 } }).ok);
	std::vector<Move> botMoves = game.legalMoves(PlayerId::Bot);
	REQUIRE_EQ(botMoves.size(), static_cast<std::size_t>(1));
	REQUIRE_EQ(botMoves.front().cardId, nineC);
	REQUIRE(game.play(PlayerId::Bot, botMoves.front()).ok);
	REQUIRE(game.advanceAfterTrick().ok);
	REQUIRE(game.phase() == Phase::AwaitLead);
	obs = game.observationFor(PlayerId::Human);
	REQUIRE(!obs.ownTable[0].top.has_value());
	REQUIRE(!obs.ownTable[0].hasCovered);
	REQUIRE_EQ(obs.history.size(), static_cast<std::size_t>(2));
	REQUIRE(!obs.currentTrick.lead.has_value());
	REQUIRE(game.checkInvariants());
}

TEST(NextLeaderIsFollowerWhoWins) {
	const CardId as = cardIdOf(Rank::ACE, Suit::SPADES);
	const CardId eightC = cardIdOf(Rank::EIGHT, Suit::CLUBS);
	const CardId ah = cardIdOf(Rank::ACE, Suit::HEARTS);
	const CardId kh = cardIdOf(Rank::KING, Suit::HEARTS);
	const CardId qh = cardIdOf(Rank::QUEEN, Suit::HEARTS);
	const CardId ac = cardIdOf(Rank::ACE, Suit::CLUBS);
	const CardId ad = cardIdOf(Rank::ACE, Suit::DIAMONDS);
	const CardId kd = cardIdOf(Rank::KING, Suit::DIAMONDS);
	const CardId qd = cardIdOf(Rank::QUEEN, Suit::DIAMONDS);
	const CardId jd = cardIdOf(Rank::JACK, Suit::DIAMONDS);
	const CardId tenD = cardIdOf(Rank::TEN, Suit::DIAMONDS);

	FixtureBuilder builder;
	builder.setHand(PlayerId::Human, 0, as);
	builder.setHand(PlayerId::Bot, 0, eightC);
	builder.setHand(PlayerId::Bot, 1, ah);
	builder.setHand(PlayerId::Bot, 2, kh);
	builder.setHand(PlayerId::Bot, 3, qh);
	builder.setHand(PlayerId::Bot, 4, ac);
	builder.setTop(PlayerId::Bot, 0, ad);
	builder.setTop(PlayerId::Bot, 1, kd);
	builder.setTop(PlayerId::Bot, 2, qd);
	builder.setTop(PlayerId::Bot, 3, jd);
	builder.setTop(PlayerId::Bot, 4, tenD);
	Game game;
	REQUIRE(game.startGameWithDeck(quickConfig(), builder.deckOrder(PlayerId::Bot),
		PlayerId::Bot, 303).ok);
	REQUIRE(game.chooseTrump(PlayerId::Human, Suit::CLUBS).ok);
	REQUIRE(game.play(PlayerId::Human,
		Move{ PlayerId::Human, as, CardSource{ CardSource::Kind::Hand, -1 } }).ok);
	REQUIRE(game.play(PlayerId::Bot,
		Move{ PlayerId::Bot, eightC, CardSource{ CardSource::Kind::Hand, -1 } }).ok);
	REQUIRE(game.phase() == Phase::TrickComplete);
	PlayerObservation completeObs = game.observationFor(PlayerId::Human);
	REQUIRE_EQ(*completeObs.currentTrick.winner, PlayerId::Bot);
	REQUIRE(game.advanceAfterTrick().ok);
	REQUIRE(game.phase() == Phase::AwaitLead);
	PlayerObservation humanObs = game.observationFor(PlayerId::Human);
	PlayerObservation botObs = game.observationFor(PlayerId::Bot);
	REQUIRE_EQ(*humanObs.currentActor, PlayerId::Bot);
	REQUIRE_EQ(*humanObs.leader, PlayerId::Bot);
	REQUIRE_EQ(*botObs.currentActor, PlayerId::Bot);
	REQUIRE(game.legalMoves(PlayerId::Human).empty());
	REQUIRE(!game.legalMoves(PlayerId::Bot).empty());
	REQUIRE(game.checkInvariants());
}

TEST(IllegalActionsAreNonMutating) {
	const CardId as = cardIdOf(Rank::ACE, Suit::SPADES);
	const CardId kc = cardIdOf(Rank::KING, Suit::CLUBS);
	const CardId ac = cardIdOf(Rank::ACE, Suit::CLUBS);
	const CardId eightS = cardIdOf(Rank::EIGHT, Suit::SPADES);
	const CardId eightC = cardIdOf(Rank::EIGHT, Suit::CLUBS);
	const CardId ah = cardIdOf(Rank::ACE, Suit::HEARTS);
	const CardId kh = cardIdOf(Rank::KING, Suit::HEARTS);
	const CardId qh = cardIdOf(Rank::QUEEN, Suit::HEARTS);
	const CardId ad = cardIdOf(Rank::ACE, Suit::DIAMONDS);
	const CardId kd = cardIdOf(Rank::KING, Suit::DIAMONDS);
	const CardId qd = cardIdOf(Rank::QUEEN, Suit::DIAMONDS);
	const CardId jd = cardIdOf(Rank::JACK, Suit::DIAMONDS);
	const CardId tenD = cardIdOf(Rank::TEN, Suit::DIAMONDS);

	FixtureBuilder builder;
	builder.setHand(PlayerId::Human, 0, as);
	builder.setTop(PlayerId::Human, 0, ac);
	builder.setBottom(PlayerId::Human, 0, kc);
	builder.setHand(PlayerId::Bot, 0, eightS);
	builder.setHand(PlayerId::Bot, 1, eightC);
	builder.setHand(PlayerId::Bot, 2, ah);
	builder.setHand(PlayerId::Bot, 3, kh);
	builder.setHand(PlayerId::Bot, 4, qh);
	builder.setTop(PlayerId::Bot, 0, ad);
	builder.setTop(PlayerId::Bot, 1, kd);
	builder.setTop(PlayerId::Bot, 2, qd);
	builder.setTop(PlayerId::Bot, 3, jd);
	builder.setTop(PlayerId::Bot, 4, tenD);
	Game game;
	REQUIRE(game.startGameWithDeck(quickConfig(), builder.deckOrder(PlayerId::Bot),
		PlayerId::Bot, 404).ok);
	std::string before = game.debugStateString();
	REQUIRE(!game.play(PlayerId::Human,
		Move{ PlayerId::Human, as, CardSource{ CardSource::Kind::Hand, -1 } }).ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(!game.advanceAfterTrick().ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(!game.pullCard(PlayerId::Human, 0).ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(!game.returnCard(PlayerId::Human, as).ok);
	REQUIRE_EQ(game.debugStateString(), before);

	REQUIRE(game.chooseTrump(PlayerId::Human, Suit::CLUBS).ok);
	before = game.debugStateString();
	REQUIRE(!game.play(PlayerId::Human,
		Move{ PlayerId::Human, eightS, CardSource{ CardSource::Kind::Hand, -1 } }).ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(!game.play(PlayerId::Human,
		Move{ PlayerId::Human, kc, CardSource{ CardSource::Kind::Table, 0 } }).ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(!game.play(PlayerId::Human,
		Move{ PlayerId::Human, ad, CardSource{ CardSource::Kind::Table, 0 } }).ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(!game.advanceAfterTrick().ok);
	REQUIRE_EQ(game.debugStateString(), before);

	const Move leadMove{ PlayerId::Human, as, CardSource{ CardSource::Kind::Hand, -1 } };
	REQUIRE(game.play(PlayerId::Human, leadMove).ok);
	before = game.debugStateString();
	REQUIRE(!game.play(PlayerId::Human, leadMove).ok);
	REQUIRE_EQ(game.debugStateString(), before);
	Result wrongSuit = game.play(PlayerId::Bot,
		Move{ PlayerId::Bot, eightC, CardSource{ CardSource::Kind::Hand, -1 } });
	REQUIRE(!wrongSuit.ok);
	REQUIRE(wrongSuit.error.find("Follow Spades") != std::string::npos);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(!game.advanceAfterTrick().ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(game.play(PlayerId::Bot,
		Move{ PlayerId::Bot, eightS, CardSource{ CardSource::Kind::Hand, -1 } }).ok);
	REQUIRE(game.phase() == Phase::TrickComplete);
	REQUIRE(game.checkInvariants());
}

TEST(FinalTrickAndRoundResult) {
	Game game;
	PlayerObservation finalObs = startAndPlayFixture(game, fixtureDealer15,
		quickConfig(), PlayerId::Human, 505);
	REQUIRE(game.phase() == Phase::RoundOver);
	REQUIRE(finalObs.completedTricks == 15);
	REQUIRE(finalObs.hand.empty());
	REQUIRE_EQ(finalObs.handCounts[0], 0);
	REQUIRE_EQ(finalObs.handCounts[1], 0);
	REQUIRE_EQ(finalObs.history.size(), static_cast<std::size_t>(15));
	REQUIRE(!finalObs.currentTrick.lead.has_value());
	REQUIRE(!finalObs.currentTrick.follow.has_value());
	REQUIRE(!finalObs.currentTrick.winner.has_value());
	for (int i = 0; i < 5; ++i) {
		REQUIRE(!finalObs.ownTable[static_cast<std::size_t>(i)].top.has_value());
		REQUIRE(!finalObs.ownTable[static_cast<std::size_t>(i)].hasCovered);
	}
	REQUIRE(game.legalMoves(PlayerId::Human).empty());
	REQUIRE(game.legalMoves(PlayerId::Bot).empty());
	REQUIRE_EQ(finalObs.tricksWon[0], 15);
	REQUIRE_EQ(finalObs.tricksWon[1], 0);
	std::optional<RoundResult> result = game.roundResult();
	REQUIRE(result.has_value());
	REQUIRE_EQ(result->roundNumber, 1);
	REQUIRE_EQ(result->dealer, PlayerId::Human);
	REQUIRE_EQ(result->caller, PlayerId::Bot);
	REQUIRE_EQ(result->quota[0], 7);
	REQUIRE_EQ(result->quota[1], 8);
	REQUIRE_EQ(result->tricks[0], 15);
	REQUIRE_EQ(result->tricks[1], 0);
	REQUIRE_EQ(result->delta[0], 8);
	REQUIRE_EQ(result->delta[1], -8);
	REQUIRE_EQ(result->delta[0] + result->delta[1], 0);
	REQUIRE(result->winner == PlayerId::Human);
	REQUIRE(!result->draw);
	REQUIRE_EQ(game.matchResult().roundsPlayed, 1);
	REQUIRE_EQ(game.matchResult().rounds.size(), static_cast<std::size_t>(1));

	std::set<CardId> captured;
	for (const PlayedTrick &trick : finalObs.history) {
		REQUIRE(captured.insert(trick.lead.card.id).second);
		REQUIRE(captured.insert(trick.follow.card.id).second);
		REQUIRE(trick.lead.player != trick.follow.player);
		REQUIRE(trick.winner == PlayerId::Human);
	}
	REQUIRE_EQ(captured.size(), static_cast<std::size_t>(30));
	const std::string before = game.debugStateString();
	REQUIRE(!game.advanceAfterTrick().ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(!game.play(PlayerId::Human,
		Move{ PlayerId::Human, cardIdOf(Rank::ACE, Suit::CLUBS),
			CardSource{ CardSource::Kind::Hand, -1 } }).ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(game.roundResult().has_value());
	REQUIRE_EQ(game.roundResult()->delta[0], 8);
	REQUIRE(game.checkInvariants());
}

TEST(ScoreTable) {
	const std::array<std::pair<int, int>, 6> rows = { {
		{7, 8}, {8, 7}, {10, 5}, {6, 9}, {0, 15}, {15, 0}
	} };
	const std::array<int, 6> dealerDeltas = { 0, 1, 3, -1, -7, 8 };
	for (std::size_t i = 0; i < rows.size(); ++i) {
		RoundResult result = Rules::scoreRound(3, PlayerId::Human,
			rows[i].first, rows[i].second);
		REQUIRE_EQ(result.roundNumber, 3);
		REQUIRE_EQ(result.dealer, PlayerId::Human);
		REQUIRE_EQ(result.caller, PlayerId::Bot);
		REQUIRE_EQ(result.quota[playerIndex(PlayerId::Human)], 7);
		REQUIRE_EQ(result.quota[playerIndex(PlayerId::Bot)], 8);
		REQUIRE_EQ(result.delta[playerIndex(PlayerId::Human)], dealerDeltas[i]);
		REQUIRE_EQ(result.delta[playerIndex(PlayerId::Bot)], -dealerDeltas[i]);
		REQUIRE_EQ(result.delta[0] + result.delta[1], 0);
		if (dealerDeltas[i] > 0) {
			REQUIRE(result.winner == PlayerId::Human);
			REQUIRE(!result.draw);
		}
		else if (dealerDeltas[i] < 0) {
			REQUIRE(result.winner == PlayerId::Bot);
			REQUIRE(!result.draw);
		}
		else {
			REQUIRE(!result.winner.has_value());
			REQUIRE(result.draw);
		}
	}
	RoundResult botDealer = Rules::scoreRound(4, PlayerId::Bot, 8, 7);
	REQUIRE_EQ(botDealer.quota[playerIndex(PlayerId::Bot)], 7);
	REQUIRE_EQ(botDealer.quota[playerIndex(PlayerId::Human)], 8);
	REQUIRE_EQ(botDealer.delta[playerIndex(PlayerId::Human)], 0);
	REQUIRE_EQ(botDealer.delta[playerIndex(PlayerId::Bot)], 0);
	REQUIRE(botDealer.draw);
}

TEST(OutOfOrderAdvanceAndAckRejected) {
	Game game;
	REQUIRE(game.startGame(quickConfig(), 606, PlayerId::Bot).ok);
	std::string before = game.debugStateString();
	REQUIRE(!game.advanceAfterTrick().ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(!game.acknowledgeRound().ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(!game.startNextRound().ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(game.chooseTrump(PlayerId::Human, Suit::HEARTS).ok);
	before = game.debugStateString();
	REQUIRE(!game.advanceAfterTrick().ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(!game.acknowledgeRound().ok);
	REQUIRE_EQ(game.debugStateString(), before);
	std::vector<Move> moves = game.legalMoves(PlayerId::Human);
	REQUIRE(!moves.empty());
	REQUIRE(game.play(PlayerId::Human, moves.front()).ok);
	before = game.debugStateString();
	REQUIRE(!game.advanceAfterTrick().ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(game.phase() == Phase::AwaitFollow);
	std::vector<Move> follow = game.legalMoves(PlayerId::Bot);
	REQUIRE(!follow.empty());
	REQUIRE(game.play(PlayerId::Bot, follow.front()).ok);
	REQUIRE(game.phase() == Phase::TrickComplete);
	REQUIRE(game.advanceAfterTrick().ok);
	REQUIRE(game.phase() == Phase::AwaitLead);
	before = game.debugStateString();
	REQUIRE(!game.advanceAfterTrick().ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(!game.acknowledgeRound().ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(game.checkInvariants());
}

std::string observationFingerprint(const PlayerObservation &obs) {
	std::ostringstream out;
	out << "viewer=" << static_cast<int>(obs.viewer)
		<< ";mode=" << static_cast<int>(obs.mode)
		<< ";diff=" << static_cast<int>(obs.difficulty)
		<< ";special=" << obs.specialSevens
		<< ";exEnabled=" << obs.exchangeEnabled
		<< ";round=" << obs.roundNumber
		<< ";total=" << obs.totalRounds
		<< ";phase=" << static_cast<int>(obs.phase)
		<< ";trump=" << (obs.trump.has_value() ? static_cast<int>(*obs.trump) : -1)
		<< ";dealer=" << static_cast<int>(obs.dealer)
		<< ";caller=" << static_cast<int>(obs.caller)
		<< ";leader=" << (obs.leader.has_value() ? static_cast<int>(*obs.leader) : -1)
		<< ";actor=" << (obs.currentActor.has_value() ? static_cast<int>(*obs.currentActor) : -1);
	for (int i = 0; i < kPlayerCount; ++i) {
		out << ";q" << i << "=" << obs.quota[static_cast<std::size_t>(i)]
			<< ";t" << i << "=" << obs.tricksWon[static_cast<std::size_t>(i)]
			<< ";ms" << i << "=" << obs.matchScore[static_cast<std::size_t>(i)]
			<< ";hc" << i << "=" << obs.handCounts[static_cast<std::size_t>(i)];
	}
	out << ";hand=" << joinInts(handIds(obs));
	for (int i = 0; i < kStackCount; ++i) {
		const PublicStack &own = obs.ownTable[static_cast<std::size_t>(i)];
		const PublicStack &other = obs.opponentTable[static_cast<std::size_t>(i)];
		out << ";ot" << i << "=" << (own.top.has_value() ? own.top->id : -1)
			<< ":" << own.hasCovered
			<< ";pt" << i << "=" << (other.top.has_value() ? other.top->id : -1)
			<< ":" << other.hasCovered;
	}
	out << ";history=";
	for (const PlayedTrick &trick : obs.history) {
		out << "(" << static_cast<int>(trick.lead.player) << ":" << trick.lead.card.id
			<< "," << static_cast<int>(trick.follow.player) << ":" << trick.follow.card.id
			<< "," << static_cast<int>(trick.winner) << ")";
	}
	out << ";trick=";
	if (obs.currentTrick.lead.has_value()) {
		out << static_cast<int>(obs.currentTrick.lead->player) << ":"
			<< obs.currentTrick.lead->card.id << ":"
			<< static_cast<int>(obs.currentTrick.lead->source.kind) << ":"
			<< obs.currentTrick.lead->source.stackIndex;
	}
	out << "/";
	if (obs.currentTrick.follow.has_value()) {
		out << static_cast<int>(obs.currentTrick.follow->player) << ":"
			<< obs.currentTrick.follow->card.id << ":"
			<< static_cast<int>(obs.currentTrick.follow->source.kind) << ":"
			<< obs.currentTrick.follow->source.stackIndex;
	}
	out << "/";
	if (obs.currentTrick.winner.has_value()) {
		out << static_cast<int>(*obs.currentTrick.winner);
	}
	out << ";legal=";
	for (const Move &move : obs.legalMoves) {
		out << move.cardId << ":"
			<< static_cast<int>(move.source.kind) << ":" << move.source.stackIndex << ",";
	}
	out << ";completed=" << obs.completedTricks
		<< ";totalTricks=" << obs.totalTricks
		<< ";exRem=" << obs.exchangeRemaining
		<< ";exWinner=" << (obs.exchangeWinner.has_value() ? static_cast<int>(*obs.exchangeWinner) : -1)
		<< ";exLoser=" << (obs.exchangeLoser.has_value() ? static_cast<int>(*obs.exchangeLoser) : -1)
		<< ";isExWinner=" << obs.viewerIsExchangeWinner
		<< ";pulled=" << (obs.exchangePulledCard.has_value() ? obs.exchangePulledCard->id : -1)
		<< ";lastRet=" << (obs.exchangeLastReturnedCard.has_value()
			? obs.exchangeLastReturnedCard->id : -1)
		<< ";exLog=";
	for (const ExchangeRecord &record : obs.exchangeLog) {
		out << "(" << record.taken.id << "," << record.returned.id << ")";
	}
	return out.str();
}

PlayerObservation followObservationAfterLead(CardId leadId, Suit trump,
	const std::vector<CardId> &followerAvailable, bool specialSevens = true,
	Difficulty difficulty = Difficulty::Normal) {
	if (followerAvailable.size() != 10) {
		throw Failure("Follow observation requires 10 follower cards.");
	}
	FixtureBuilder builder;
	builder.setHand(PlayerId::Human, 0, leadId);
	for (int i = 0; i < 5; ++i) {
		builder.setHand(PlayerId::Bot, i, followerAvailable[static_cast<std::size_t>(i)]);
		builder.setTop(PlayerId::Bot, i, followerAvailable[static_cast<std::size_t>(5 + i)]);
	}
	FixtureBuilder complete = builder;
	GameConfig config = quickConfig(specialSevens);
	config.difficulty = difficulty;
	Game game;
	REQUIRE(game.startGameWithDeck(config, complete.deckOrder(PlayerId::Bot),
		PlayerId::Bot, 88).ok);
	REQUIRE(game.chooseTrump(PlayerId::Human, trump).ok);
	REQUIRE(game.play(PlayerId::Human,
		Move{ PlayerId::Human, leadId, CardSource{ CardSource::Kind::Hand, -1 } }).ok);
	return game.observationFor(PlayerId::Bot);
}

TEST(BotTrumpSelectionUsesOnlyInitialHand) {
	const CardId ah = cardIdOf(Rank::ACE, Suit::HEARTS);
	const CardId kh = cardIdOf(Rank::KING, Suit::HEARTS);
	const CardId qh = cardIdOf(Rank::QUEEN, Suit::HEARTS);
	const CardId as = cardIdOf(Rank::ACE, Suit::SPADES);
	const CardId ks = cardIdOf(Rank::KING, Suit::SPADES);
	const CardId sevenH = cardIdOf(Rank::SEVEN, Suit::HEARTS);
	const CardId ac = cardIdOf(Rank::ACE, Suit::CLUBS);
	const CardId ad = cardIdOf(Rank::ACE, Suit::DIAMONDS);

	PlayerObservation obs;
	obs.viewer = PlayerId::Bot;
	obs.phase = Phase::ChooseTrump;
	obs.caller = PlayerId::Bot;
	obs.difficulty = Difficulty::Normal;
	obs.specialSevens = true;
	obs.hand = { cardOf(Rank::ACE, Suit::HEARTS), cardOf(Rank::KING, Suit::HEARTS),
		cardOf(Rank::QUEEN, Suit::HEARTS), cardOf(Rank::ACE, Suit::SPADES),
		cardOf(Rank::KING, Suit::SPADES) };
	Bot bot(1);
	REQUIRE(bot.chooseTrump(obs) == Suit::HEARTS);
	REQUIRE_EQ(obs.hand.size(), static_cast<std::size_t>(5));

	obs.hand = { cardOf(Rank::ACE, Suit::HEARTS), cardOf(Rank::ACE, Suit::SPADES),
		cardOf(Rank::ACE, Suit::CLUBS), cardOf(Rank::ACE, Suit::DIAMONDS),
		cardOf(Rank::SEVEN, Suit::HEARTS) };
	REQUIRE(bot.chooseTrump(obs) == Suit::HEARTS);

	obs.specialSevens = false;
	obs.hand = { cardOf(Rank::SEVEN, Suit::HEARTS), cardOf(Rank::ACE, Suit::HEARTS),
		cardOf(Rank::ACE, Suit::SPADES), cardOf(Rank::ACE, Suit::CLUBS),
		cardOf(Rank::ACE, Suit::DIAMONDS) };
	REQUIRE(bot.chooseTrump(obs) == Suit::HEARTS);

	obs.specialSevens = true;
	obs.difficulty = Difficulty::Easy;
	std::set<Suit> seen;
	for (std::uint32_t seed = 0; seed < 50; ++seed) {
		Bot easyBot(seed);
		const Suit choice = easyBot.chooseTrump(obs);
		REQUIRE(Rules::isValidSuit(choice));
		seen.insert(choice);
	}
	REQUIRE(!seen.empty());
	(void)ah;
	(void)kh;
	(void)qh;
	(void)as;
	(void)ks;
	(void)sevenH;
	(void)ac;
	(void)ad;
}

TEST(BotExchangeReturnRespectsPulledAndValues) {
	PlayerObservation obs;
	obs.viewer = PlayerId::Bot;
	obs.phase = Phase::ExchangeReturn;
	obs.difficulty = Difficulty::Normal;
	obs.specialSevens = true;
	obs.exchangePulledCard = cardOf(Rank::KING, Suit::DIAMONDS);
	obs.hand = { cardOf(Rank::SEVEN, Suit::HEARTS), cardOf(Rank::SEVEN, Suit::SPADES),
		cardOf(Rank::ACE, Suit::HEARTS), cardOf(Rank::EIGHT, Suit::DIAMONDS),
		cardOf(Rank::NINE, Suit::DIAMONDS), cardOf(Rank::KING, Suit::DIAMONDS) };
	Bot bot(2);
	REQUIRE_EQ(bot.chooseExchangeReturn(obs), cardIdOf(Rank::EIGHT, Suit::DIAMONDS));

	obs.exchangePulledCard = cardOf(Rank::EIGHT, Suit::DIAMONDS);
	REQUIRE_EQ(bot.chooseExchangeReturn(obs), cardIdOf(Rank::NINE, Suit::DIAMONDS));
	REQUIRE(bot.chooseExchangeReturn(obs) != cardIdOf(Rank::EIGHT, Suit::DIAMONDS));

	obs.difficulty = Difficulty::Easy;
	for (std::uint32_t seed = 0; seed < 40; ++seed) {
		Bot easyBot(seed);
		const CardId returned = easyBot.chooseExchangeReturn(obs);
		REQUIRE(returned != cardIdOf(Rank::EIGHT, Suit::DIAMONDS));
		REQUIRE(containsCardId(handIds(obs), returned));
	}
	for (std::uint32_t seed = 0; seed < 40; ++seed) {
		Bot pullBot(seed);
		const int slot = pullBot.chooseExchangePullSlot(obs);
		REQUIRE(slot >= 0 && slot < 5);
	}
}

TEST(BotNormalFollowHeuristics) {
	const CardId eightC = cardIdOf(Rank::EIGHT, Suit::CLUBS);
	const CardId nineC = cardIdOf(Rank::NINE, Suit::CLUBS);
	const CardId ac = cardIdOf(Rank::ACE, Suit::CLUBS);
	const CardId ah = cardIdOf(Rank::ACE, Suit::HEARTS);
	const CardId kh = cardIdOf(Rank::KING, Suit::HEARTS);
	const CardId qh = cardIdOf(Rank::QUEEN, Suit::HEARTS);
	const CardId ad = cardIdOf(Rank::ACE, Suit::DIAMONDS);
	const CardId kd = cardIdOf(Rank::KING, Suit::DIAMONDS);
	const CardId qd = cardIdOf(Rank::QUEEN, Suit::DIAMONDS);
	const CardId jd = cardIdOf(Rank::JACK, Suit::DIAMONDS);
	const CardId tenD = cardIdOf(Rank::TEN, Suit::DIAMONDS);
	const CardId nineD = cardIdOf(Rank::NINE, Suit::DIAMONDS);
	const CardId eightD = cardIdOf(Rank::EIGHT, Suit::DIAMONDS);
	const CardId as = cardIdOf(Rank::ACE, Suit::SPADES);
	const CardId eightS = cardIdOf(Rank::EIGHT, Suit::SPADES);
	const CardId sevenS = cardIdOf(Rank::SEVEN, Suit::SPADES);
	const CardId sevenH = cardIdOf(Rank::SEVEN, Suit::HEARTS);

	{
		PlayerObservation obs = followObservationAfterLead(eightC, Suit::DIAMONDS,
			{ nineC, ac, ah, kh, qh, ad, kd, qd, jd, tenD });
		Bot bot(3);
		Move move = bot.chooseMove(obs);
		REQUIRE_EQ(move.cardId, nineC);
	}
	{
		PlayerObservation obs = followObservationAfterLead(as, Suit::CLUBS,
			{ ah, kh, qh, ad, kd, qd, jd, tenD, nineD, eightD });
		Bot bot(4);
		Move move = bot.chooseMove(obs);
		REQUIRE_EQ(move.cardId, eightD);
	}
	{
		PlayerObservation obs = followObservationAfterLead(ad, Suit::DIAMONDS,
			{ sevenS, ah, kh, qh, eightD, kd, qd, jd, tenD, nineD });
		Bot bot(5);
		Move move = bot.chooseMove(obs);
		REQUIRE_EQ(move.cardId, sevenS);
	}
	{
		PlayerObservation obs = followObservationAfterLead(sevenS, Suit::DIAMONDS,
			{ sevenH, ah, kh, qh, eightD, kd, qd, jd, tenD, nineD });
		Bot bot(6);
		Move move = bot.chooseMove(obs);
		REQUIRE_EQ(move.cardId, sevenH);
	}
	{
		PlayerObservation obs = followObservationAfterLead(as, Suit::DIAMONDS,
			{ eightS, ah, kh, qh, ac, kd, qd, jd, tenD, nineD });
		REQUIRE_EQ(obs.legalMoves.size(), static_cast<std::size_t>(1));
		Bot bot(7);
		Move move = bot.chooseMove(obs);
		REQUIRE_EQ(move.cardId, eightS);
	}
	{
		PlayerObservation obs = followObservationAfterLead(eightC, Suit::DIAMONDS,
			{ nineC, ac, ah, kh, qh, ad, kd, qd, jd, tenD },
			true, Difficulty::Easy);
		std::set<CardId> seen;
		for (std::uint32_t seed = 0; seed < 30; ++seed) {
			Bot easyBot(seed);
			Move move = easyBot.chooseMove(obs);
			REQUIRE(containsMove(obs.legalMoves, move));
			seen.insert(move.cardId);
		}
		REQUIRE(!seen.empty());
	}
}

TEST(BotChoicesIgnoreHiddenAllocations) {
	const CardId as = cardIdOf(Rank::ACE, Suit::SPADES);
	const CardId ac = cardIdOf(Rank::ACE, Suit::CLUBS);
	const CardId kc = cardIdOf(Rank::KING, Suit::CLUBS);
	const CardId qc = cardIdOf(Rank::QUEEN, Suit::CLUBS);
	const CardId jc = cardIdOf(Rank::JACK, Suit::CLUBS);
	const CardId tenC = cardIdOf(Rank::TEN, Suit::CLUBS);
	const CardId ah = cardIdOf(Rank::ACE, Suit::HEARTS);
	const CardId kh = cardIdOf(Rank::KING, Suit::HEARTS);
	const CardId qh = cardIdOf(Rank::QUEEN, Suit::HEARTS);
	const CardId ad = cardIdOf(Rank::ACE, Suit::DIAMONDS);
	const CardId kd = cardIdOf(Rank::KING, Suit::DIAMONDS);
	const CardId sevenH = cardIdOf(Rank::SEVEN, Suit::HEARTS);
	const CardId eightD = cardIdOf(Rank::EIGHT, Suit::DIAMONDS);
	const CardId nineD = cardIdOf(Rank::NINE, Suit::DIAMONDS);
	const CardId tenD = cardIdOf(Rank::TEN, Suit::DIAMONDS);
	const CardId jd = cardIdOf(Rank::JACK, Suit::DIAMONDS);
	const CardId hj = cardIdOf(Rank::JACK, Suit::HEARTS);
	const CardId tenH = cardIdOf(Rank::TEN, Suit::HEARTS);
	const CardId nineH = cardIdOf(Rank::NINE, Suit::HEARTS);
	const CardId eightH = cardIdOf(Rank::EIGHT, Suit::HEARTS);
	const CardId ks = cardIdOf(Rank::KING, Suit::SPADES);
	const CardId qs = cardIdOf(Rank::QUEEN, Suit::SPADES);
	const CardId js = cardIdOf(Rank::JACK, Suit::SPADES);
	const CardId tenS = cardIdOf(Rank::TEN, Suit::SPADES);

	auto setCommon = [&](FixtureBuilder &builder) {
		builder.setHand(PlayerId::Human, 0, as);
		builder.setTop(PlayerId::Human, 0, ac);
		builder.setTop(PlayerId::Human, 1, kc);
		builder.setTop(PlayerId::Human, 2, qc);
		builder.setTop(PlayerId::Human, 3, jc);
		builder.setTop(PlayerId::Human, 4, tenC);
		builder.setHand(PlayerId::Bot, 0, sevenH);
		builder.setHand(PlayerId::Bot, 1, eightD);
		builder.setHand(PlayerId::Bot, 2, nineD);
		builder.setHand(PlayerId::Bot, 3, tenD);
		builder.setHand(PlayerId::Bot, 4, jd);
		builder.setTop(PlayerId::Bot, 0, ah);
		builder.setTop(PlayerId::Bot, 1, kh);
		builder.setTop(PlayerId::Bot, 2, qh);
		builder.setTop(PlayerId::Bot, 3, ad);
		builder.setTop(PlayerId::Bot, 4, kd);
	};

	FixtureBuilder builderA;
	setCommon(builderA);
	builderA.setHand(PlayerId::Human, 1, hj);
	builderA.setHand(PlayerId::Human, 2, tenH);
	builderA.setHand(PlayerId::Human, 3, nineH);
	builderA.setHand(PlayerId::Human, 4, eightH);

	FixtureBuilder builderB;
	setCommon(builderB);
	builderB.setHand(PlayerId::Human, 1, ks);
	builderB.setHand(PlayerId::Human, 2, qs);
	builderB.setHand(PlayerId::Human, 3, js);
	builderB.setHand(PlayerId::Human, 4, tenS);

	GameConfig config = quickConfig(true);
	Game gameA;
	Game gameB;
	REQUIRE(gameA.startGameWithDeck(config, builderA.deckOrder(PlayerId::Bot),
		PlayerId::Bot, 111).ok);
	REQUIRE(gameB.startGameWithDeck(config, builderB.deckOrder(PlayerId::Bot),
		PlayerId::Bot, 111).ok);
	REQUIRE(gameA.chooseTrump(PlayerId::Human, Suit::DIAMONDS).ok);
	REQUIRE(gameB.chooseTrump(PlayerId::Human, Suit::DIAMONDS).ok);
	REQUIRE(gameA.play(PlayerId::Human,
		Move{ PlayerId::Human, as, CardSource{ CardSource::Kind::Hand, -1 } }).ok);
	REQUIRE(gameB.play(PlayerId::Human,
		Move{ PlayerId::Human, as, CardSource{ CardSource::Kind::Hand, -1 } }).ok);
	REQUIRE(gameA.debugStateString() != gameB.debugStateString());

	PlayerObservation obsA = gameA.observationFor(PlayerId::Bot);
	PlayerObservation obsB = gameB.observationFor(PlayerId::Bot);
	REQUIRE_EQ(observationFingerprint(obsA), observationFingerprint(obsB));
	REQUIRE(!obsA.legalMoves.empty());

	Bot botA(98765);
	Bot botB(98765);
	const Move moveA = botA.chooseMove(obsA);
	const Move moveB = botB.chooseMove(obsB);
	REQUIRE(moveA == moveB);
	REQUIRE(containsMove(obsA.legalMoves, moveA));
}

TEST(ObservationsRedactHiddenCards) {
	const CardId as = cardIdOf(Rank::ACE, Suit::SPADES);
	const CardId ks = cardIdOf(Rank::KING, Suit::SPADES);
	const CardId qs = cardIdOf(Rank::QUEEN, Suit::SPADES);
	const CardId js = cardIdOf(Rank::JACK, Suit::SPADES);
	const CardId tenS = cardIdOf(Rank::TEN, Suit::SPADES);
	const CardId ah = cardIdOf(Rank::ACE, Suit::HEARTS);
	const CardId kh = cardIdOf(Rank::KING, Suit::HEARTS);
	const CardId qh = cardIdOf(Rank::QUEEN, Suit::HEARTS);
	const CardId jh = cardIdOf(Rank::JACK, Suit::HEARTS);
	const CardId tenH = cardIdOf(Rank::TEN, Suit::HEARTS);

	FixtureBuilder builder;
	builder.setHand(PlayerId::Human, 0, as);
	builder.setHand(PlayerId::Human, 1, ks);
	builder.setHand(PlayerId::Human, 2, qs);
	builder.setHand(PlayerId::Human, 3, js);
	builder.setHand(PlayerId::Human, 4, tenS);
	builder.setHand(PlayerId::Bot, 0, ah);
	builder.setHand(PlayerId::Bot, 1, kh);
	builder.setHand(PlayerId::Bot, 2, qh);
	builder.setHand(PlayerId::Bot, 3, jh);
	builder.setHand(PlayerId::Bot, 4, tenH);
	builder.fill();

	std::vector<CardId> humanHand = {
		as, ks, qs, js, tenS
	};
	std::vector<CardId> botHand = {
		ah, kh, qh, jh, tenH
	};
	std::vector<CardId> covered;
	for (int p = 0; p < kPlayerCount; ++p) {
		for (int i = 0; i < 5; ++i) {
			covered.push_back(*builder.bottom[static_cast<std::size_t>(p)][static_cast<std::size_t>(i)]);
		}
	}

	Game game;
	REQUIRE(game.startGameWithDeck(quickConfig(), builder.deckOrder(PlayerId::Human),
		PlayerId::Human, 222).ok);
	PlayerObservation humanObs = game.observationFor(PlayerId::Human);
	PlayerObservation botObs = game.observationFor(PlayerId::Bot);
	for (CardId id : botHand) {
		REQUIRE(!observationContainsCardId(humanObs, id));
	}
	for (CardId id : humanHand) {
		REQUIRE(!observationContainsCardId(botObs, id));
	}
	for (CardId id : covered) {
		REQUIRE(!observationContainsCardId(humanObs, id));
		REQUIRE(!observationContainsCardId(botObs, id));
	}
	REQUIRE(game.chooseTrump(PlayerId::Bot, Suit::HEARTS).ok);
	humanObs = game.observationFor(PlayerId::Human);
	botObs = game.observationFor(PlayerId::Bot);
	for (CardId id : botHand) {
		REQUIRE(!observationContainsCardId(humanObs, id));
	}
	for (CardId id : humanHand) {
		REQUIRE(!observationContainsCardId(botObs, id));
	}
	for (CardId id : covered) {
		REQUIRE(!observationContainsCardId(humanObs, id));
		REQUIRE(!observationContainsCardId(botObs, id));
	}
}

void runExchangeCountCase(const FixtureSpec &spec, int expectedDelta, PlayerId firstDealer) {
	const std::string context = "exchange delta " + std::to_string(expectedDelta)
		+ " dealer " + std::to_string(playerIndex(firstDealer));
	GameConfig config = matchConfig(true, true);
	Game game;
	startAndPlayFixture(game, spec, config, firstDealer, 700 + static_cast<std::uint32_t>(expectedDelta));
	REQUIRE(game.phase() == Phase::RoundOver);
	std::optional<RoundResult> round = game.roundResult();
	REQUIRE(round.has_value());
	REQUIRE_EQ(round->delta[playerIndex(firstDealer)], expectedDelta);
	REQUIRE_EQ(round->delta[playerIndex(otherPlayer(firstDealer))], -expectedDelta);
	REQUIRE(round->winner == firstDealer);
	REQUIRE(!round->draw);
	REQUIRE_EQ(round->tricks[playerIndex(firstDealer)], 7 + expectedDelta);

	const PlayerId winner = firstDealer;
	const PlayerId loser = otherPlayer(firstDealer);
	const PlayerId previousDealer = game.dealer();
	const PlayerId previousCaller = game.caller();
	REQUIRE_EQ(game.startNextRound().ok, true);
	REQUIRE_EQ(game.roundNumber(), 2);
	REQUIRE_EQ(game.dealer(), previousCaller);
	REQUIRE_EQ(game.caller(), previousDealer);
	REQUIRE(game.phase() == Phase::ExchangePull);
	REQUIRE_EQ(game.exchangeRemaining(), expectedDelta);
	REQUIRE_EQ(game.undealtCount(), 20);

	std::string before = game.debugStateString();
	REQUIRE(!game.chooseTrump(game.caller(), Suit::HEARTS).ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(!game.startNextRound().ok);
	REQUIRE_EQ(game.debugStateString(), before);

	CardId previousPulled = -1;
	for (int i = 0; i < expectedDelta; ++i) {
		PlayerObservation obsWinner = game.observationFor(winner);
		PlayerObservation obsLoser = game.observationFor(loser);
		REQUIRE(obsWinner.phase == Phase::ExchangePull);
		REQUIRE_EQ(obsWinner.exchangeRemaining, expectedDelta - i);
		REQUIRE(obsWinner.exchangeWinner.has_value());
		REQUIRE_EQ(*obsWinner.exchangeWinner, winner);
		REQUIRE(obsWinner.exchangeLoser.has_value());
		REQUIRE_EQ(*obsWinner.exchangeLoser, loser);
		REQUIRE(obsWinner.viewerIsExchangeWinner);
		REQUIRE(!obsLoser.viewerIsExchangeWinner);
		REQUIRE(!obsWinner.trump.has_value());
		REQUIRE_EQ(obsWinner.hand.size(), static_cast<std::size_t>(5));
		REQUIRE_EQ(obsLoser.hand.size(), static_cast<std::size_t>(5));
		REQUIRE_EQ(obsWinner.handCounts[playerIndex(winner)], 5);
		REQUIRE_EQ(obsWinner.handCounts[playerIndex(loser)], 5);
		REQUIRE(!obsWinner.exchangePulledCard.has_value());
		REQUIRE(!obsLoser.exchangePulledCard.has_value());
		REQUIRE_EQ(obsWinner.exchangeLog.size(), static_cast<std::size_t>(i));
		REQUIRE(!obsWinner.legalMoves.empty() == false);

		const std::vector<CardId> loserHandIds = handIds(obsLoser);
		std::set<CardId> previouslyReturned;
		for (const ExchangeRecord &record : obsWinner.exchangeLog) {
			previouslyReturned.insert(record.returned.id);
		}
		for (CardId id : loserHandIds) {
			if (previouslyReturned.count(id) == 0) {
				REQUIRE(!observationContainsCardId(obsWinner, id));
			}
		}

		before = game.debugStateString();
		REQUIRE(!game.pullCard(loser, 0).ok);
		REQUIRE_EQ(game.debugStateString(), before);
		REQUIRE(!game.pullCard(winner, -1).ok);
		REQUIRE_EQ(game.debugStateString(), before);
		REQUIRE(!game.pullCard(winner, 5).ok);
		REQUIRE_EQ(game.debugStateString(), before);
		REQUIRE(!game.returnCard(winner, loserHandIds.front()).ok);
		REQUIRE_EQ(game.debugStateString(), before);

		const int slot = (i * 2 + 1) % 5;
		REQUIRE(game.pullCard(winner, slot).ok);
		REQUIRE(game.phase() == Phase::ExchangeReturn);
		obsWinner = game.observationFor(winner);
		obsLoser = game.observationFor(loser);
		REQUIRE_EQ(obsWinner.hand.size(), static_cast<std::size_t>(6));
		REQUIRE_EQ(obsLoser.hand.size(), static_cast<std::size_t>(4));
		REQUIRE_EQ(obsWinner.handCounts[playerIndex(winner)], 6);
		REQUIRE_EQ(obsWinner.handCounts[playerIndex(loser)], 4);
		REQUIRE(obsWinner.exchangePulledCard.has_value());
		REQUIRE(obsLoser.exchangePulledCard.has_value());
		const CardId pulled = obsWinner.exchangePulledCard->id;
		REQUIRE_EQ(obsLoser.exchangePulledCard->id, pulled);
		REQUIRE(containsCardId(obsWinner.hand, pulled));
		REQUIRE(!containsCardId(obsLoser.hand, pulled));

		const std::vector<CardId> remainingLoserHand = handIds(obsLoser);
		for (CardId id : remainingLoserHand) {
			if (previouslyReturned.count(id) == 0) {
				REQUIRE(!observationContainsCardId(obsWinner, id));
			}
		}

		before = game.debugStateString();
		REQUIRE(!game.returnCard(winner, pulled).ok);
		REQUIRE_EQ(game.debugStateString(), before);
		REQUIRE(!game.returnCard(loser, obsWinner.hand.front().id).ok);
		REQUIRE_EQ(game.debugStateString(), before);
		REQUIRE(!game.returnCard(winner, 999999).ok);
		REQUIRE_EQ(game.debugStateString(), before);

		CardId returnId = -1;
		if (i == 1 && previousPulled != -1 && previousPulled != pulled
			&& containsCardId(obsWinner.hand, previousPulled)) {
			returnId = previousPulled;
		}
		if (returnId == -1) {
			for (const Card &card : obsWinner.hand) {
				if (card.id != pulled) {
					returnId = card.id;
					break;
				}
			}
		}
		REQUIRE(returnId != -1);
		REQUIRE(returnId != pulled);
		REQUIRE(containsCardId(obsWinner.hand, returnId));
		REQUIRE(game.returnCard(winner, returnId).ok);
		if (i == 1 && previousPulled != -1 && previousPulled != pulled) {
			REQUIRE_EQ(returnId, previousPulled);
		}

		obsWinner = game.observationFor(winner);
		obsLoser = game.observationFor(loser);
		REQUIRE_EQ(obsWinner.hand.size(), static_cast<std::size_t>(5));
		REQUIRE_EQ(obsLoser.hand.size(), static_cast<std::size_t>(5));
		REQUIRE_EQ(obsWinner.handCounts[playerIndex(winner)], 5);
		REQUIRE_EQ(obsWinner.handCounts[playerIndex(loser)], 5);
		REQUIRE(containsCardId(obsLoser.hand, returnId));
		REQUIRE(!containsCardId(obsWinner.hand, returnId));
		REQUIRE_EQ(obsWinner.exchangeLog.size(), static_cast<std::size_t>(i + 1));
		REQUIRE_EQ(obsLoser.exchangeLog.size(), static_cast<std::size_t>(i + 1));
		REQUIRE_EQ(obsWinner.exchangeLog.back().taken.id, pulled);
		REQUIRE_EQ(obsWinner.exchangeLog.back().returned.id, returnId);
		REQUIRE_EQ(obsLoser.exchangeLog.back().taken.id, pulled);
		REQUIRE_EQ(obsLoser.exchangeLog.back().returned.id, returnId);
		REQUIRE(game.checkInvariants());
		if (i == 0) {
			previousPulled = pulled;
		}
		if (i + 1 < expectedDelta) {
			REQUIRE(game.phase() == Phase::ExchangePull);
			REQUIRE_EQ(game.exchangeRemaining(), expectedDelta - i - 1);
		}
		else {
			REQUIRE(game.phase() == Phase::ChooseTrump);
			REQUIRE_EQ(game.exchangeRemaining(), 0);
			REQUIRE(!obsWinner.exchangeWinner.has_value());
			REQUIRE(!obsLoser.exchangeWinner.has_value());
			REQUIRE(!obsWinner.exchangePulledCard.has_value());
			REQUIRE_EQ(obsWinner.exchangeLog.size(), static_cast<std::size_t>(expectedDelta));
		}
	}

	PlayerObservation afterExchange = game.observationFor(winner);
	REQUIRE(afterExchange.phase == Phase::ChooseTrump);
	REQUIRE(!afterExchange.trump.has_value());
	REQUIRE_EQ(afterExchange.exchangeRemaining, 0);
	REQUIRE_EQ(afterExchange.exchangeLog.size(), static_cast<std::size_t>(expectedDelta));
	REQUIRE_EQ(game.undealtCount(), 20);
	REQUIRE_EQ(game.observationFor(loser).hand.size(), static_cast<std::size_t>(5));

	REQUIRE(game.chooseTrump(game.caller(), Suit::DIAMONDS).ok);
	REQUIRE(game.phase() == Phase::AwaitLead);
	PlayerObservation dealt = game.observationFor(PlayerId::Human);
	REQUIRE_EQ(dealt.quota[playerIndex(game.dealer())], 7);
	REQUIRE_EQ(dealt.quota[playerIndex(game.caller())], 8);
	REQUIRE(dealt.trump.has_value());
	REQUIRE_EQ(dealt.handCounts[0], 5);
	REQUIRE_EQ(dealt.handCounts[1], 5);
	PlayerObservation leaderObs = game.observationFor(game.caller());
	REQUIRE_EQ(leaderObs.legalMoves.size(), static_cast<std::size_t>(10));
	REQUIRE(game.checkInvariants());
	(void)context;
}

TEST(ExchangeDeltaCountsOneThreeEight) {
	runExchangeCountCase(fixtureDealer8, 1, PlayerId::Human);
	runExchangeCountCase(fixtureDealer8, 1, PlayerId::Bot);
	runExchangeCountCase(fixtureDealer10, 3, PlayerId::Human);
	runExchangeCountCase(fixtureDealer10, 3, PlayerId::Bot);
	runExchangeCountCase(fixtureDealer15, 8, PlayerId::Human);
	runExchangeCountCase(fixtureDealer15, 8, PlayerId::Bot);
}

TEST(ExchangeDrawDisabledAndQuickGames) {
	for (PlayerId dealer : { PlayerId::Human, PlayerId::Bot }) {
		Game drawGame;
		startAndPlayFixture(drawGame, fixtureDealer7, matchConfig(true, true), dealer, 801);
		std::optional<RoundResult> drawResult = drawGame.roundResult();
		REQUIRE(drawResult.has_value());
		REQUIRE_EQ(drawResult->delta[0], 0);
		REQUIRE_EQ(drawResult->delta[1], 0);
		REQUIRE(!drawResult->winner.has_value());
		REQUIRE(drawResult->draw);
		const PlayerId previousCaller = drawGame.caller();
		const PlayerId previousDealer = drawGame.dealer();
		REQUIRE(drawGame.startNextRound().ok);
		REQUIRE(drawGame.phase() == Phase::ChooseTrump);
		REQUIRE_EQ(drawGame.exchangeRemaining(), 0);
		REQUIRE_EQ(drawGame.dealer(), previousCaller);
		REQUIRE_EQ(drawGame.caller(), previousDealer);
		REQUIRE_EQ(drawGame.roundNumber(), 2);
		REQUIRE(drawGame.observationFor(PlayerId::Human).exchangeLog.empty());
		REQUIRE_EQ(drawGame.observationFor(PlayerId::Human).quota[playerIndex(drawGame.dealer())], 7);
		REQUIRE_EQ(drawGame.observationFor(PlayerId::Human).quota[playerIndex(drawGame.caller())], 8);
		REQUIRE(drawGame.checkInvariants());
	}

	{
		Game disabledGame;
		GameConfig disabled = matchConfig(true, false);
		startAndPlayFixture(disabledGame, fixtureDealer15, disabled, PlayerId::Human, 802);
		REQUIRE_EQ(disabledGame.roundResult()->delta[0], 8);
		const PlayerId previousCaller = disabledGame.caller();
		const PlayerId previousDealer = disabledGame.dealer();
		REQUIRE(disabledGame.startNextRound().ok);
		REQUIRE(disabledGame.phase() == Phase::ChooseTrump);
		REQUIRE_EQ(disabledGame.exchangeRemaining(), 0);
		REQUIRE_EQ(disabledGame.dealer(), previousCaller);
		REQUIRE_EQ(disabledGame.caller(), previousDealer);
		REQUIRE(disabledGame.observationFor(PlayerId::Human).exchangeLog.empty());
		REQUIRE_EQ(disabledGame.observationFor(PlayerId::Human).matchScore[0], 8);
		REQUIRE_EQ(disabledGame.observationFor(PlayerId::Human).matchScore[1], -8);
		REQUIRE(disabledGame.checkInvariants());
	}

	{
		Game quickGame;
		startAndPlayFixture(quickGame, fixtureDealer15, quickConfig(), PlayerId::Human, 803);
		REQUIRE_EQ(quickGame.roundResult()->delta[0], 8);
		const PlayerId previousCaller = quickGame.caller();
		const PlayerId previousDealer = quickGame.dealer();
		REQUIRE(quickGame.startNextRound().ok);
		REQUIRE(quickGame.phase() == Phase::ChooseTrump);
		REQUIRE_EQ(quickGame.dealer(), previousCaller);
		REQUIRE_EQ(quickGame.caller(), previousDealer);
		REQUIRE_EQ(quickGame.roundNumber(), 1);
		REQUIRE_EQ(quickGame.exchangeRemaining(), 0);
		REQUIRE(!quickGame.roundResult().has_value());
		const PlayerObservation quickObs = quickGame.observationFor(PlayerId::Human);
		REQUIRE(quickObs.exchangeLog.empty());
		REQUIRE_EQ(quickObs.matchScore[0], 0);
		REQUIRE_EQ(quickObs.matchScore[1], 0);
		REQUIRE_EQ(quickGame.matchResult().roundsPlayed, 0);
		REQUIRE_EQ(quickGame.matchResult().score[0], 0);
		REQUIRE_EQ(quickObs.quota[playerIndex(quickGame.dealer())], 7);
		REQUIRE_EQ(quickObs.quota[playerIndex(quickGame.caller())], 8);
		REQUIRE(quickGame.checkInvariants());
	}
}

TEST(MatchFourRoundsCumulativeAndRestart) {
	for (std::uint32_t seed = 1; seed <= 8; ++seed) {
		GameConfig config = matchConfig(true, true, 4);
		Game game;
		REQUIRE(game.startGame(config, 1000 + seed).ok);
		RandomAgent humanAgent(2000 + seed);
		RandomAgent botAgent(3000 + seed);

		const PlayerId firstDealer = game.dealer();
		PlayerId previousDealer = firstDealer;
		PlayerId previousCaller = otherPlayer(firstDealer);
		std::optional<RoundResult> previousResult;
		std::array<int, kPlayerCount> expectedScore{ 0, 0 };

		for (int round = 1; round <= 4; ++round) {
			const std::string context = "match seed " + std::to_string(seed)
				+ " round " + std::to_string(round);
			REQUIRE_EQ(game.roundNumber(), round);
			if (round == 1) {
				REQUIRE_EQ(game.dealer(), firstDealer);
				REQUIRE_EQ(game.caller(), otherPlayer(firstDealer));
			}
			else {
				REQUIRE_EQ(game.dealer(), previousCaller);
				REQUIRE_EQ(game.caller(), previousDealer);
			}
			PlayerObservation beforeRound = game.observationFor(PlayerId::Human);
			REQUIRE_EQ(beforeRound.quota[playerIndex(game.dealer())], 7);
			REQUIRE_EQ(beforeRound.quota[playerIndex(game.caller())], 8);
			if (round == 1) {
				REQUIRE(game.phase() == Phase::ChooseTrump);
				REQUIRE_EQ(game.exchangeRemaining(), 0);
			}
			else if (config.exchangeEnabled && previousResult.has_value()
				&& previousResult->winner.has_value()
				&& previousResult->delta[playerIndex(*previousResult->winner)] > 0) {
				const PlayerId exchangeWinner = *previousResult->winner;
				const int expectedExchanges = previousResult->delta[playerIndex(exchangeWinner)];
				REQUIRE(game.phase() == Phase::ExchangePull);
				REQUIRE_EQ(game.exchangeRemaining(), expectedExchanges);
				PlayerObservation winnerObs = game.observationFor(exchangeWinner);
				PlayerObservation loserObs = game.observationFor(otherPlayer(exchangeWinner));
				REQUIRE(winnerObs.exchangeWinner.has_value());
				REQUIRE_EQ(*winnerObs.exchangeWinner, exchangeWinner);
				REQUIRE_EQ(winnerObs.exchangeRemaining, expectedExchanges);
				REQUIRE(winnerObs.viewerIsExchangeWinner);
				REQUIRE(!loserObs.viewerIsExchangeWinner);
			}
			else {
				REQUIRE(game.phase() == Phase::ChooseTrump);
				REQUIRE_EQ(game.exchangeRemaining(), 0);
				REQUIRE(game.observationFor(PlayerId::Human).exchangeLog.empty());
			}

			driveRound(game, humanAgent, botAgent, context);
			REQUIRE(game.phase() == Phase::RoundOver);
			std::optional<RoundResult> rr = game.roundResult();
			REQUIRE(rr.has_value());
			REQUIRE_EQ(rr->roundNumber, round);
			REQUIRE_EQ(rr->dealer, game.dealer());
			REQUIRE_EQ(rr->caller, game.caller());
			REQUIRE_EQ(rr->tricks[0] + rr->tricks[1], 15);
			REQUIRE_EQ(rr->quota[playerIndex(rr->dealer)], 7);
			REQUIRE_EQ(rr->quota[playerIndex(rr->caller)], 8);
			REQUIRE_EQ(rr->delta[0] + rr->delta[1], 0);
			for (int p = 0; p < kPlayerCount; ++p) {
				REQUIRE_EQ(rr->delta[static_cast<std::size_t>(p)],
					rr->tricks[static_cast<std::size_t>(p)]
						- rr->quota[static_cast<std::size_t>(p)]);
				expectedScore[static_cast<std::size_t>(p)] +=
					rr->delta[static_cast<std::size_t>(p)];
			}
			if (rr->delta[0] > 0) {
				REQUIRE(rr->winner == PlayerId::Human);
				REQUIRE(!rr->draw);
			}
			else if (rr->delta[1] > 0) {
				REQUIRE(rr->winner == PlayerId::Bot);
				REQUIRE(!rr->draw);
			}
			else {
				REQUIRE(!rr->winner.has_value());
				REQUIRE(rr->draw);
			}

			MatchResult mr = game.matchResult();
			REQUIRE_EQ(mr.roundsPlayed, round);
			REQUIRE_EQ(mr.rounds.size(), static_cast<std::size_t>(round));
			REQUIRE(mr.score == expectedScore);
			REQUIRE_EQ(mr.complete, round == 4);
			PlayerObservation afterRound = game.observationFor(PlayerId::Human);
			REQUIRE(afterRound.matchScore == expectedScore);
			REQUIRE_EQ(afterRound.tricksWon[0] + afterRound.tricksWon[1], 15);
			REQUIRE(game.checkInvariants());

			previousDealer = game.dealer();
			previousCaller = game.caller();
			previousResult = rr;
			if (round < 4) {
				const std::string beforeAck = game.debugStateString();
				REQUIRE(!game.acknowledgeRound().ok);
				REQUIRE_EQ(game.debugStateString(), beforeAck);
				REQUIRE(game.startNextRound().ok);
			}
		}

		REQUIRE(game.phase() == Phase::RoundOver);
		const std::string beforeFinalStart = game.debugStateString();
		REQUIRE(!game.startNextRound().ok);
		REQUIRE_EQ(game.debugStateString(), beforeFinalStart);
		REQUIRE_EQ(game.exchangeRemaining(), 0);
		MatchResult finalResult = game.matchResult();
		REQUIRE(finalResult.complete);
		REQUIRE_EQ(finalResult.roundsPlayed, 4);
		REQUIRE(finalResult.score == expectedScore);
		REQUIRE_EQ(finalResult.rounds.size(), static_cast<std::size_t>(4));
		if (expectedScore[0] > expectedScore[1]) {
			REQUIRE(finalResult.winner == PlayerId::Human);
			REQUIRE(!finalResult.draw);
		}
		else if (expectedScore[1] > expectedScore[0]) {
			REQUIRE(finalResult.winner == PlayerId::Bot);
			REQUIRE(!finalResult.draw);
		}
		else {
			REQUIRE(!finalResult.winner.has_value());
			REQUIRE(finalResult.draw);
		}

		REQUIRE(game.acknowledgeRound().ok);
		REQUIRE(game.phase() == Phase::MatchOver);
		const std::string beforeReack = game.debugStateString();
		REQUIRE(!game.acknowledgeRound().ok);
		REQUIRE_EQ(game.debugStateString(), beforeReack);

		REQUIRE(game.restartGame(9000 + seed, PlayerId::Human).ok);
		REQUIRE(game.phase() == Phase::ChooseTrump);
		REQUIRE_EQ(game.roundNumber(), 1);
		REQUIRE_EQ(game.dealer(), PlayerId::Human);
		REQUIRE_EQ(game.caller(), PlayerId::Bot);
		REQUIRE(!game.roundResult().has_value());
		const MatchResult restarted = game.matchResult();
		REQUIRE_EQ(restarted.roundsPlayed, 0);
		REQUIRE_EQ(restarted.score[0], 0);
		REQUIRE_EQ(restarted.score[1], 0);
		REQUIRE(!restarted.complete);
		REQUIRE_EQ(game.exchangeRemaining(), 0);
		REQUIRE(game.observationFor(PlayerId::Human).exchangeLog.empty());
		REQUIRE_EQ(game.undealtCount(), 20);
		REQUIRE(game.checkInvariants());
	}
}

TEST(MatchFinalDrawResult) {
	GameConfig config = matchConfig(true, true, 1);
	Game game;
	startAndPlayFixture(game, fixtureDealer7, config, PlayerId::Bot, 9999);
	REQUIRE(game.phase() == Phase::RoundOver);
	MatchResult result = game.matchResult();
	REQUIRE(result.complete);
	REQUIRE_EQ(result.roundsPlayed, 1);
	REQUIRE_EQ(result.score[0], 0);
	REQUIRE_EQ(result.score[1], 0);
	REQUIRE(result.draw);
	REQUIRE(!result.winner.has_value());
	REQUIRE_EQ(game.exchangeRemaining(), 0);
	const std::string before = game.debugStateString();
	REQUIRE(!game.startNextRound().ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE(game.acknowledgeRound().ok);
	REQUIRE(game.phase() == Phase::MatchOver);
	REQUIRE(game.matchResult().draw);
}

void checkRestarted(Game &game, const std::string &context) {
	REQUIRE(game.restartGame(777, PlayerId::Human).ok);
	REQUIRE(game.phase() == Phase::ChooseTrump);
	REQUIRE_EQ(game.roundNumber(), 1);
	REQUIRE_EQ(game.dealer(), PlayerId::Human);
	REQUIRE_EQ(game.caller(), PlayerId::Bot);
	REQUIRE(!game.trump().has_value());
	REQUIRE(!game.roundResult().has_value());
	REQUIRE_EQ(game.exchangeRemaining(), 0);
	REQUIRE_EQ(game.undealtCount(), 20);
	const MatchResult match = game.matchResult();
	REQUIRE_EQ(match.roundsPlayed, 0);
	REQUIRE_EQ(match.score[0], 0);
	REQUIRE_EQ(match.score[1], 0);
	PlayerObservation obs = game.observationFor(PlayerId::Human);
	REQUIRE_EQ(obs.hand.size(), static_cast<std::size_t>(5));
	REQUIRE(obs.exchangeLog.empty());
	REQUIRE_EQ(obs.matchScore[0], 0);
	REQUIRE_EQ(obs.matchScore[1], 0);
	REQUIRE(game.checkInvariants());
	std::string error;
	if (!game.checkInvariants(&error)) {
		throw Failure(context + ": " + error);
	}
}

TEST(RestartFromEveryActivePhase) {
	{
		Game game;
		checkRestarted(game, "Idle");
	}
	{
		Game game;
		REQUIRE(game.startGame(quickConfig(), 11, PlayerId::Human).ok);
		REQUIRE(game.phase() == Phase::ChooseTrump);
		checkRestarted(game, "ChooseTrump");
	}
	{
		Game game;
		REQUIRE(game.startGame(quickConfig(), 12, PlayerId::Human).ok);
		REQUIRE(game.chooseTrump(PlayerId::Bot, Suit::HEARTS).ok);
		REQUIRE(game.phase() == Phase::AwaitLead);
		checkRestarted(game, "AwaitLead");
	}
	{
		Game game;
		REQUIRE(game.startGame(quickConfig(), 13, PlayerId::Human).ok);
		REQUIRE(game.chooseTrump(PlayerId::Bot, Suit::HEARTS).ok);
		std::vector<Move> moves = game.legalMoves(PlayerId::Bot);
		REQUIRE(!moves.empty());
		REQUIRE(game.play(PlayerId::Bot, moves.front()).ok);
		REQUIRE(game.phase() == Phase::AwaitFollow);
		checkRestarted(game, "AwaitFollow");
	}
	{
		Game game;
		REQUIRE(game.startGame(quickConfig(), 14, PlayerId::Human).ok);
		REQUIRE(game.chooseTrump(PlayerId::Bot, Suit::HEARTS).ok);
		std::vector<Move> lead = game.legalMoves(PlayerId::Bot);
		REQUIRE(!lead.empty());
		REQUIRE(game.play(PlayerId::Bot, lead.front()).ok);
		std::vector<Move> follow = game.legalMoves(PlayerId::Human);
		REQUIRE(!follow.empty());
		REQUIRE(game.play(PlayerId::Human, follow.front()).ok);
		REQUIRE(game.phase() == Phase::TrickComplete);
		checkRestarted(game, "TrickComplete");
	}
	{
		Game game;
		startAndPlayFixture(game, fixtureDealer15, quickConfig(), PlayerId::Human, 15);
		REQUIRE(game.phase() == Phase::RoundOver);
		checkRestarted(game, "RoundOver");
	}
	{
		Game game;
		startAndPlayFixture(game, fixtureDealer15, matchConfig(true, true), PlayerId::Human, 16);
		REQUIRE(game.startNextRound().ok);
		REQUIRE(game.phase() == Phase::ExchangePull);
		checkRestarted(game, "ExchangePull");
	}
	{
		Game game;
		startAndPlayFixture(game, fixtureDealer15, matchConfig(true, true), PlayerId::Human, 17);
		REQUIRE(game.startNextRound().ok);
		REQUIRE(game.phase() == Phase::ExchangePull);
		REQUIRE(game.pullCard(PlayerId::Human, 0).ok);
		REQUIRE(game.phase() == Phase::ExchangeReturn);
		checkRestarted(game, "ExchangeReturn");
	}
	{
		Game game;
		startAndPlayFixture(game, fixtureDealer15, matchConfig(true, true, 1), PlayerId::Human, 18);
		REQUIRE(game.phase() == Phase::RoundOver);
		REQUIRE(game.acknowledgeRound().ok);
		REQUIRE(game.phase() == Phase::MatchOver);
		checkRestarted(game, "MatchOver");
	}
}

template <typename HumanAgent, typename BotAgent>
RoundResult runQuickSimulation(HumanAgent &human, BotAgent &bot, bool specialSevens,
	std::uint32_t seed, const std::string &label) {
	const std::string context = label + " special=" + (specialSevens ? "true" : "false")
		+ " seed=" + std::to_string(seed);
	GameConfig config = quickConfig(specialSevens);
	Game game;
	Result start = game.startGame(config, seed);
	if (!start.ok) {
		throw Failure(context + ": start failed: " + start.error);
	}
	driveRound(game, human, bot, context);
	if (game.phase() != Phase::RoundOver) {
		throw Failure(context + ": round did not end in RoundOver");
	}
	std::optional<RoundResult> result = game.roundResult();
	if (!result.has_value()) {
		throw Failure(context + ": missing round result");
	}
	if (result->tricks[0] + result->tricks[1] != 15) {
		throw Failure(context + ": trick totals do not sum to 15");
	}
	if (result->delta[0] + result->delta[1] != 0) {
		throw Failure(context + ": deltas do not sum to zero");
	}
	if (result->delta[0] > 0 && (!result->winner.has_value() || *result->winner != PlayerId::Human)) {
		throw Failure(context + ": human delta winner mismatch");
	}
	if (result->delta[1] > 0 && (!result->winner.has_value() || *result->winner != PlayerId::Bot)) {
		throw Failure(context + ": bot delta winner mismatch");
	}
	if (result->delta[0] == 0 && result->delta[1] == 0 && (!result->draw || result->winner.has_value())) {
		throw Failure(context + ": draw mismatch");
	}
	if (game.undealtCount() != 0) {
		throw Failure(context + ": undealt cards remain");
	}
	std::string invariantError;
	if (!game.checkInvariants(&invariantError)) {
		throw Failure(context + ": invariants: " + invariantError);
	}
	return *result;
}

TEST(QuickSimulationsRandomAndBotVariants) {
	const std::uint32_t kSimRounds = 1000;
	for (bool specialSevens : { true, false }) {
		for (std::uint32_t seed = 0; seed < kSimRounds; ++seed) {
			{
				RandomAgent human(seed * 3 + 1);
				RandomAgent bot(seed * 3 + 2);
				runQuickSimulation(human, bot, specialSevens, seed, "random-vs-random");
			}
			{
				if ((seed & 1u) == 0u) {
					Bot humanBot(seed * 3 + 11);
					RandomAgent randomBot(seed * 3 + 17);
					runQuickSimulation(humanBot, randomBot, specialSevens, seed,
						"bot-vs-random(human-bot)");
				}
				else {
					RandomAgent randomHuman(seed * 3 + 19);
					Bot botAgent(seed * 3 + 23);
					runQuickSimulation(randomHuman, botAgent, specialSevens, seed,
						"bot-vs-random(bot-bot)");
				}
			}
			{
				Bot humanBot(seed * 3 + 31);
				Bot botAgent(seed * 3 + 37);
				runQuickSimulation(humanBot, botAgent, specialSevens, seed, "bot-vs-bot");
			}
		}
	}
}

template <typename HumanAgent, typename BotAgent>
void runMatchSimulation(const GameConfig &config, std::uint32_t seed,
	HumanAgent &human, BotAgent &bot, const std::string &label) {
	const std::string context = label + " special=" + (config.specialSevens ? "true" : "false")
		+ " exchange=" + (config.exchangeEnabled ? "true" : "false")
		+ " seed=" + std::to_string(seed);
	Game game;
	Result start = game.startGame(config, seed);
	if (!start.ok) {
		throw Failure(context + ": start failed: " + start.error);
	}
	std::array<int, kPlayerCount> expectedScore{ 0, 0 };
	std::optional<RoundResult> previousResult;
	for (int round = 1; round <= config.matchRounds; ++round) {
		const std::string roundContext = context + " round=" + std::to_string(round);
		if (round == 1) {
			REQUIRE(game.phase() == Phase::ChooseTrump);
		}
		else if (config.exchangeEnabled && previousResult.has_value()
			&& previousResult->winner.has_value()
			&& previousResult->delta[playerIndex(*previousResult->winner)] > 0) {
			REQUIRE(game.phase() == Phase::ExchangePull);
			REQUIRE_EQ(game.exchangeRemaining(),
				previousResult->delta[playerIndex(*previousResult->winner)]);
		}
		else {
			REQUIRE(game.phase() == Phase::ChooseTrump);
			REQUIRE_EQ(game.exchangeRemaining(), 0);
		}
		driveRound(game, human, bot, roundContext);
		REQUIRE(game.phase() == Phase::RoundOver);
		std::optional<RoundResult> rr = game.roundResult();
		REQUIRE(rr.has_value());
		REQUIRE_EQ(rr->roundNumber, round);
		REQUIRE_EQ(rr->tricks[0] + rr->tricks[1], 15);
		REQUIRE_EQ(rr->delta[0] + rr->delta[1], 0);
		for (int p = 0; p < kPlayerCount; ++p) {
			expectedScore[static_cast<std::size_t>(p)] +=
				rr->delta[static_cast<std::size_t>(p)];
		}
		MatchResult mr = game.matchResult();
		REQUIRE_EQ(mr.roundsPlayed, round);
		REQUIRE(mr.score == expectedScore);
		REQUIRE_EQ(mr.complete, round == config.matchRounds);
		if (round < config.matchRounds) {
			REQUIRE(game.startNextRound().ok);
		}
		previousResult = rr;
	}
	REQUIRE(game.phase() == Phase::RoundOver);
	const std::string before = game.debugStateString();
	REQUIRE(!game.startNextRound().ok);
	REQUIRE_EQ(game.debugStateString(), before);
	REQUIRE_EQ(game.exchangeRemaining(), 0);
	REQUIRE(game.acknowledgeRound().ok);
	REQUIRE(game.phase() == Phase::MatchOver);
	MatchResult finalResult = game.matchResult();
	REQUIRE(finalResult.complete);
	REQUIRE_EQ(finalResult.roundsPlayed, config.matchRounds);
	REQUIRE(finalResult.score == expectedScore);
	if (expectedScore[0] > expectedScore[1]) {
		REQUIRE(finalResult.winner == PlayerId::Human);
		REQUIRE(!finalResult.draw);
	}
	else if (expectedScore[1] > expectedScore[0]) {
		REQUIRE(finalResult.winner == PlayerId::Bot);
		REQUIRE(!finalResult.draw);
	}
	else {
		REQUIRE(!finalResult.winner.has_value());
		REQUIRE(finalResult.draw);
	}
	REQUIRE(game.restartGame(seed + 50000).ok);
	REQUIRE(game.phase() == Phase::ChooseTrump);
	REQUIRE_EQ(game.roundNumber(), 1);
	REQUIRE_EQ(game.exchangeRemaining(), 0);
	REQUIRE_EQ(game.matchResult().roundsPlayed, 0);
	REQUIRE_EQ(game.matchResult().score[0], 0);
	REQUIRE_EQ(game.matchResult().score[1], 0);
	REQUIRE(game.checkInvariants());
}

TEST(MatchSimulationsExchangeOnAndOff) {
	for (bool specialSevens : { true, false }) {
		for (bool exchangeEnabled : { true, false }) {
			GameConfig config = matchConfig(specialSevens, exchangeEnabled, 4);
			for (std::uint32_t seed = 0; seed < 25; ++seed) {
				RandomAgent human(seed * 5 + 41);
				RandomAgent bot(seed * 5 + 43);
				runMatchSimulation(config, 6000 + seed, human, bot, "random-vs-random match");
			}
			for (std::uint32_t seed = 0; seed < 10; ++seed) {
				if ((seed & 1u) == 0u) {
					Bot humanBot(seed * 7 + 101);
					RandomAgent randomBot(seed * 7 + 103);
					runMatchSimulation(config, 7000 + seed, humanBot, randomBot,
						"bot-vs-random match");
				}
				else {
					RandomAgent randomHuman(seed * 7 + 107);
					Bot botAgent(seed * 7 + 109);
					runMatchSimulation(config, 7000 + seed, randomHuman, botAgent,
						"random-vs-bot match");
				}
			}
		}
	}
}

TEST(BotNormalVsEasyComparison) {
	const int roundsPerOrientation = 150;
	int normalWins = 0;
	int easyWins = 0;
	int draws = 0;
	const bool specialSevens = true;
	for (int seed = 0; seed < roundsPerOrientation; ++seed) {
		const std::uint32_t gameSeed = static_cast<std::uint32_t>(seed + 8000);
		{
			Bot normal(static_cast<std::uint32_t>(seed * 11 + 1001), Difficulty::Normal);
			Bot easy(static_cast<std::uint32_t>(seed * 11 + 1003), Difficulty::Easy);
			RoundResult result = runQuickSimulation(normal, easy, specialSevens,
				gameSeed, "normal-as-human-vs-easy");
			if (result.winner.has_value() && *result.winner == PlayerId::Human) {
				++normalWins;
			}
			else if (result.winner.has_value()) {
				++easyWins;
			}
			else {
				++draws;
			}
		}
		{
			Bot easy(static_cast<std::uint32_t>(seed * 11 + 2001), Difficulty::Easy);
			Bot normal(static_cast<std::uint32_t>(seed * 11 + 2003), Difficulty::Normal);
			RoundResult result = runQuickSimulation(easy, normal, specialSevens,
				gameSeed, "easy-as-human-vs-normal");
			if (result.winner.has_value() && *result.winner == PlayerId::Bot) {
				++normalWins;
			}
			else if (result.winner.has_value()) {
				++easyWins;
			}
			else {
				++draws;
			}
		}
	}
	const int total = roundsPerOrientation * 2;
	REQUIRE_EQ(normalWins + easyWins + draws, total);
	std::cout << "Normal vs Easy balanced-role quick games (" << total << " rounds): "
		<< "Normal " << normalWins << ", Easy " << easyWins << ", Draws " << draws << "\n";
}

}

int main(int argc, char **argv) {
	const std::string filter = argc > 1 ? argv[1] : "";
	int passed = 0;
	int failed = 0;
	for (const TestCase &test : registry()) {
		if (!filter.empty() && std::string(test.name).find(filter) == std::string::npos) {
			continue;
		}
		try {
			test.fn();
			++passed;
			std::cout << "PASS " << test.name << "\n";
		}
		catch (const std::exception &error) {
			++failed;
			std::cout << "FAIL " << test.name << ": " << error.what() << "\n";
		}
	}
	std::cout << "\n" << passed << " passed, " << failed << " failed, "
		<< gChecks << " checks\n";
	return failed == 0 ? 0 : 1;
}
