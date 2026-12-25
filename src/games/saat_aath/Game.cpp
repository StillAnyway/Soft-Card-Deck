#include "Game.h"

#include <algorithm>
#include <array>
#include <sstream>
#include <utility>

namespace SoftCardDeck::SaatAath {

namespace {

template <typename T>
void appendIds(std::ostringstream &out, const std::vector<T> &cards) {
	out << "[";
	for (const Card &card : cards) {
		out << card.id << ",";
	}
	out << "]";
}

std::uint32_t combineSeeds(std::random_device &device) {
	std::uint32_t seed = device();
	seed ^= static_cast<std::uint32_t>(device()) << 16;
	seed ^= static_cast<std::uint32_t>(device()) << 8;
	return seed;
}

}

std::array<PlayerState, kPlayerCount> &Game::players() {
	return players_;
}

const std::array<PlayerState, kPlayerCount> &Game::players() const {
	return players_;
}

std::uint32_t Game::drawRandomSeed() {
	std::random_device device;
	return combineSeeds(device);
}

Result Game::startGame(const GameConfig &config,
	std::optional<std::uint32_t> seed,
	std::optional<PlayerId> firstDealer) {
	if (config.mode == GameMode::Match && config.matchRounds <= 0) {
		return Result::failure("Match length must be positive.");
	}

	config_ = config;
	const std::uint32_t actualSeed = seed.value_or(drawRandomSeed());
	initialSeed_ = actualSeed;
	rng_.seed(actualSeed);

	roundNumber_ = 0;
	roundHistory_.clear();
	matchScore_.fill(0);
	lastRoundResult_.reset();

	const int dealerRoll = std::uniform_int_distribution<int>(0, 1)(rng_);
	dealer_ = firstDealer.value_or(dealerRoll == 0 ? PlayerId::Human : PlayerId::Bot);
	roundNumber_ = 1;
	return startRoundSetup(0, std::nullopt);
}

Result Game::startGameWithDeck(const GameConfig &config,
	const std::vector<CardId> &deckOrder,
	std::optional<PlayerId> firstDealer,
	std::optional<std::uint32_t> seed) {
	if (config.mode == GameMode::Match && config.matchRounds <= 0) {
		return Result::failure("Match length must be positive.");
	}
	if (deckOrder.size() != Rules::fullDeck().size()) {
		return Result::failure("Deck fixture must contain exactly 30 cards.");
	}
	std::array<bool, 30> seen{};
	for (CardId id : deckOrder) {
		if (id < 0 || id >= static_cast<int>(seen.size()) || Rules::cardById(id) == nullptr) {
			return Result::failure("Deck fixture contains an invalid card id.");
		}
		if (seen[static_cast<std::size_t>(id)]) {
			return Result::failure("Deck fixture contains duplicate card ids.");
		}
		seen[static_cast<std::size_t>(id)] = true;
	}

	config_ = config;
	const std::uint32_t actualSeed = seed.value_or(drawRandomSeed());
	initialSeed_ = actualSeed;
	rng_.seed(actualSeed);

	roundNumber_ = 0;
	roundHistory_.clear();
	matchScore_.fill(0);
	lastRoundResult_.reset();

	const int dealerRoll = std::uniform_int_distribution<int>(0, 1)(rng_);
	dealer_ = firstDealer.value_or(dealerRoll == 0 ? PlayerId::Human : PlayerId::Bot);
	roundNumber_ = 1;
	return startRoundSetup(0, std::nullopt, &deckOrder);
}

void Game::clearRoundState() {
	for (PlayerState &state : players_) {
		state = PlayerState{};
	}
	undealt_.clear();
	quota_.fill(0);
	quota_[playerIndex(dealer_)] = 7;
	quota_[playerIndex(otherPlayer(dealer_))] = 8;
	caller_ = otherPlayer(dealer_);
	trump_.reset();
	phase_ = Phase::Idle;
	leader_ = caller_;
	currentTrick_ = Trick{};
	history_.clear();
	completedTricks_ = 0;
	lastRoundResult_.reset();
	exchangeRemaining_ = 0;
	exchangeWinner_.reset();
	exchangePulledCard_.reset();
	exchangeLastReturnedCard_.reset();
	exchangeLog_.clear();
}

Result Game::startRoundSetup(int owedExchanges, std::optional<PlayerId> exchangeWinner,
	const std::vector<CardId> *fixedDeckOrder) {
	clearRoundState();

	std::vector<Card> deck;
	if (fixedDeckOrder != nullptr) {
		deck.reserve(fixedDeckOrder->size());
		for (CardId id : *fixedDeckOrder) {
			const Card *card = Rules::cardById(id);
			if (card == nullptr) {
				return Result::failure("Deck fixture contains an invalid card id.");
			}
			deck.push_back(*card);
		}
	}
	else {
		deck = Rules::fullDeck();
		std::shuffle(deck.begin(), deck.end(), rng_);
	}

	dealPrivateCards(deck);

	if (owedExchanges > 0 && exchangeWinner.has_value()) {
		if (owedExchanges > 8) {
			return Result::failure("Exchange count is out of range.");
		}
		exchangeRemaining_ = owedExchanges;
		exchangeWinner_ = exchangeWinner;
		exchangePulledCard_.reset();
		exchangeLastReturnedCard_.reset();
		exchangeLog_.clear();
		PlayerId loser = otherPlayer(*exchangeWinner);
		std::shuffle(players_[playerIndex(loser)].hand.begin(),
			players_[playerIndex(loser)].hand.end(), rng_);
		phase_ = Phase::ExchangePull;
	}
	else {
		phase_ = Phase::ChooseTrump;
	}
	return Result::success();
}

void Game::dealPrivateCards(std::vector<Card> &deck) {
	std::size_t position = 0;
	for (int i = 0; i < 5; ++i) {
		players_[playerIndex(caller_)].hand.push_back(deck[position++]);
		players_[playerIndex(dealer_)].hand.push_back(deck[position++]);
	}
	undealt_.assign(deck.begin() + static_cast<std::ptrdiff_t>(position), deck.end());
}

Card Game::takeUndealt() {
	Card card = undealt_.front();
	undealt_.erase(undealt_.begin());
	return card;
}

void Game::dealTableCards() {
	for (int i = 0; i < kStackCount; ++i) {
		players_[playerIndex(caller_)].table[i].bottom = takeUndealt();
		players_[playerIndex(dealer_)].table[i].bottom = takeUndealt();
	}
	for (int i = 0; i < kStackCount; ++i) {
		players_[playerIndex(caller_)].table[i].top = takeUndealt();
		players_[playerIndex(dealer_)].table[i].top = takeUndealt();
	}
}

Result Game::startNextRound() {
	if (phase_ != Phase::RoundOver) {
		return Result::failure("The current round is not over.");
	}

	const PlayerId previousDealer = dealer_;
	const std::optional<RoundResult> previousResult = lastRoundResult_;

	if (config_.mode == GameMode::QuickGame) {
		roundNumber_ = 1;
		roundHistory_.clear();
		matchScore_.fill(0);
		dealer_ = otherPlayer(previousDealer);
		return startRoundSetup(0, std::nullopt);
	}

	if (roundNumber_ >= totalRounds()) {
		return Result::failure("The match is complete; view the match result.");
	}

	int owedExchanges = 0;
	std::optional<PlayerId> exchangeWinner;
	if (config_.exchangeEnabled && previousResult.has_value()
		&& previousResult->winner.has_value()) {
		const int winnerDelta =
			previousResult->delta[playerIndex(*previousResult->winner)];
		if (winnerDelta > 0) {
			owedExchanges = winnerDelta;
			exchangeWinner = previousResult->winner;
		}
	}

	dealer_ = otherPlayer(previousDealer);
	++roundNumber_;
	return startRoundSetup(owedExchanges, exchangeWinner);
}

Result Game::restartGame(std::optional<std::uint32_t> seed,
	std::optional<PlayerId> firstDealer) {
	const GameConfig preservedConfig = config_;
	return startGame(preservedConfig, seed, firstDealer);
}

Result Game::acknowledgeRound() {
	if (phase_ != Phase::RoundOver) {
		return Result::failure("No completed round is awaiting acknowledgement.");
	}
	if (config_.mode != GameMode::Match || roundNumber_ < totalRounds()) {
		return Result::failure("The match is not complete.");
	}
	phase_ = Phase::MatchOver;
	return Result::success();
}

Result Game::chooseTrump(PlayerId actor, Suit suit) {
	if (phase_ != Phase::ChooseTrump) {
		return Result::failure("Trump can only be chosen before the table is dealt.");
	}
	if (actor != caller_) {
		return Result::failure("Only the caller chooses trump.");
	}
	if (!Rules::isValidSuit(suit)) {
		return Result::failure("Invalid trump suit.");
	}
	if (undealt_.size() != 20) {
		return Result::failure("Unexpected undealt card count.");
	}

	trump_ = suit;
	dealTableCards();
	phase_ = Phase::AwaitLead;
	leader_ = caller_;
	currentTrick_ = Trick{};
	return Result::success();
}

PlayerId Game::actorForPhase() const {
	switch (phase_) {
		case Phase::AwaitLead:
			return leader_;
		case Phase::AwaitFollow:
			return otherPlayer(leader_);
		case Phase::ChooseTrump:
			return caller_;
		case Phase::ExchangePull:
		case Phase::ExchangeReturn:
			return exchangeWinner_.value_or(PlayerId::Human);
		default:
			return PlayerId::Human;
	}
}

bool Game::ownsCardFromSource(PlayerId actor, const Move &move) const {
	if (move.player != actor) {
		return false;
	}
	const PlayerState &state = players_[playerIndex(actor)];
	if (move.source.kind == CardSource::Kind::Hand) {
		for (const Card &card : state.hand) {
			if (card.id == move.cardId) {
				return true;
			}
		}
		return false;
	}
	if (move.source.stackIndex < 0 || move.source.stackIndex >= kStackCount) {
		return false;
	}
	const TableStack &stack = state.table[static_cast<std::size_t>(move.source.stackIndex)];
	return stack.top.has_value() && stack.top->id == move.cardId;
}

std::vector<Move> Game::computeLegalMoves(PlayerId actor) const {
	if (phase_ != Phase::AwaitLead && phase_ != Phase::AwaitFollow) {
		return {};
	}
	if (!trump_.has_value() || actor != actorForPhase()) {
		return {};
	}

	const PlayerState &state = players_[playerIndex(actor)];
	std::vector<Move> available;
	available.reserve(10);
	for (const Card &card : state.hand) {
		available.push_back(Move{ actor, card.id, CardSource{ CardSource::Kind::Hand, -1 } });
	}
	for (int i = 0; i < kStackCount; ++i) {
		const TableStack &stack = state.table[static_cast<std::size_t>(i)];
		if (stack.top.has_value()) {
			available.push_back(Move{ actor, stack.top->id,
				CardSource{ CardSource::Kind::Table, i } });
		}
	}

	if (phase_ == Phase::AwaitLead || !currentTrick_.lead.has_value()) {
		return available;
	}

	const Card &lead = currentTrick_.lead->card;
	const Suit leadSuit = Rules::effectiveSuit(lead, *trump_, config_.specialSevens);
	std::vector<Move> matching;
	for (const Move &move : available) {
		const Card *card = Rules::cardById(move.cardId);
		if (card != nullptr && Rules::effectiveSuit(*card, *trump_, config_.specialSevens) == leadSuit) {
			matching.push_back(move);
		}
	}
	return matching.empty() ? available : matching;
}

std::vector<Move> Game::legalMoves(PlayerId actor) const {
	return computeLegalMoves(actor);
}

void Game::removeCardForMove(PlayerId actor, const Move &move) {
	PlayerState &state = players_[playerIndex(actor)];
	if (move.source.kind == CardSource::Kind::Hand) {
		auto it = std::find_if(state.hand.begin(), state.hand.end(),
			[&](const Card &card) { return card.id == move.cardId; });
		if (it != state.hand.end()) {
			state.hand.erase(it);
		}
		return;
	}
	TableStack &stack = state.table[static_cast<std::size_t>(move.source.stackIndex)];
	if (stack.top.has_value() && stack.top->id == move.cardId) {
		stack.top.reset();
	}
}

Result Game::play(PlayerId actor, const Move &move) {
	if (phase_ != Phase::AwaitLead && phase_ != Phase::AwaitFollow) {
		return Result::failure("Cards cannot be played in the current phase.");
	}
	if (!trump_.has_value()) {
		return Result::failure("Trump has not been chosen.");
	}
	const PlayerId expectedActor = actorForPhase();
	if (actor != expectedActor || move.player != actor) {
		return Result::failure("It is not that player's turn.");
	}

	const std::vector<Move> legal = computeLegalMoves(actor);
	const auto legalIt = std::find(legal.begin(), legal.end(), move);
	if (legalIt == legal.end()) {
		if (phase_ == Phase::AwaitFollow && currentTrick_.lead.has_value()) {
			if (ownsCardFromSource(actor, move)) {
				const Suit leadSuit = Rules::effectiveSuit(currentTrick_.lead->card,
					*trump_, config_.specialSevens);
				const Card *card = Rules::cardById(move.cardId);
				if (card != nullptr
					&& Rules::effectiveSuit(*card, *trump_, config_.specialSevens) != leadSuit) {
					return Result::failure("Follow " + Rules::suitName(leadSuit) + " if you can.");
				}
			}
		}
		return Result::failure("That card is not a legal play.");
	}
	if (!ownsCardFromSource(actor, move)) {
		return Result::failure("That card is not available to play.");
	}
	if (phase_ == Phase::AwaitFollow && !currentTrick_.lead.has_value()) {
		return Result::failure("Missing lead card.");
	}

	const Card *card = Rules::cardById(move.cardId);
	if (card == nullptr) {
		return Result::failure("Unknown card.");
	}

	const TrickCard trickCard{ actor, *card, move.source };
	removeCardForMove(actor, move);

	if (phase_ == Phase::AwaitLead) {
		currentTrick_.lead = trickCard;
		phase_ = Phase::AwaitFollow;
		return Result::success();
	}

	currentTrick_.follow = trickCard;
	const PlayerId winner = Rules::trickWinner(*currentTrick_.lead, trickCard,
		*trump_, config_.specialSevens);
	currentTrick_.winner = winner;
	++players_[playerIndex(winner)].tricksWon;
	leader_ = winner;
	phase_ = Phase::TrickComplete;
	return Result::success();
}

void Game::revealPendingBottoms() {
	for (PlayerState &state : players_) {
		for (TableStack &stack : state.table) {
			if (!stack.top.has_value() && stack.bottom.has_value()) {
				stack.top = stack.bottom;
				stack.bottom.reset();
			}
		}
	}
}

Result Game::advanceAfterTrick() {
	if (phase_ != Phase::TrickComplete) {
		return Result::failure("There is no completed trick to advance.");
	}
	if (!currentTrick_.complete()) {
		return Result::failure("The current trick is incomplete.");
	}

	revealPendingBottoms();
	history_.push_back(PlayedTrick{
		*currentTrick_.lead,
		*currentTrick_.follow,
		*currentTrick_.winner
	});
	++completedTricks_;
	currentTrick_ = Trick{};

	if (completedTricks_ >= kTrickTotal) {
		phase_ = Phase::RoundOver;
		finalizeRound();
	}
	else {
		phase_ = Phase::AwaitLead;
	}
	return Result::success();
}

void Game::finalizeRound() {
	if (lastRoundResult_.has_value()) {
		return;
	}
	const RoundResult result = Rules::scoreRound(roundNumber_, dealer_,
		players_[playerIndex(PlayerId::Human)].tricksWon,
		players_[playerIndex(PlayerId::Bot)].tricksWon);
	lastRoundResult_ = result;
	roundHistory_.push_back(result);
	if (config_.mode == GameMode::Match) {
		for (int i = 0; i < kPlayerCount; ++i) {
			matchScore_[static_cast<std::size_t>(i)] +=
				result.delta[static_cast<std::size_t>(i)];
		}
	}
}

Result Game::pullCard(PlayerId actor, int anonymousSlot) {
	if (phase_ != Phase::ExchangePull || !exchangeWinner_.has_value()) {
		return Result::failure("No exchange pull is pending.");
	}
	if (actor != *exchangeWinner_) {
		return Result::failure("Only the exchange winner may pull a card.");
	}
	if (anonymousSlot < 0 || anonymousSlot >= 5) {
		return Result::failure("Invalid anonymous card slot.");
	}
	const PlayerId loser = otherPlayer(*exchangeWinner_);
	PlayerState &winnerState = players_[playerIndex(*exchangeWinner_)];
	PlayerState &loserState = players_[playerIndex(loser)];
	if (winnerState.hand.size() != 5 || loserState.hand.size() != 5) {
		return Result::failure("Exchange hands are in an unexpected state.");
	}
	if (exchangeRemaining_ <= 0) {
		return Result::failure("No exchange remains.");
	}

	const Card card = loserState.hand[static_cast<std::size_t>(anonymousSlot)];
	loserState.hand.erase(loserState.hand.begin() + anonymousSlot);
	winnerState.hand.push_back(card);
	exchangePulledCard_ = card;
	exchangeLastReturnedCard_.reset();
	phase_ = Phase::ExchangeReturn;
	return Result::success();
}

Result Game::returnCard(PlayerId actor, CardId cardId) {
	if (phase_ != Phase::ExchangeReturn || !exchangeWinner_.has_value()) {
		return Result::failure("No exchange return is pending.");
	}
	if (actor != *exchangeWinner_) {
		return Result::failure("Only the exchange winner may return a card.");
	}
	if (!exchangePulledCard_.has_value()) {
		return Result::failure("No pulled card is recorded.");
	}
	if (cardId == exchangePulledCard_->id) {
		return Result::failure("The newly drawn card cannot be returned.");
	}
	const PlayerId loser = otherPlayer(*exchangeWinner_);
	PlayerState &winnerState = players_[playerIndex(*exchangeWinner_)];
	PlayerState &loserState = players_[playerIndex(loser)];
	if (winnerState.hand.size() != 6 || loserState.hand.size() != 4) {
		return Result::failure("Exchange hands are in an unexpected state.");
	}

	auto it = std::find_if(winnerState.hand.begin(), winnerState.hand.end(),
		[&](const Card &card) { return card.id == cardId; });
	if (it == winnerState.hand.end()) {
		return Result::failure("That card is not in the winner's hand.");
	}

	const Card returned = *it;
	winnerState.hand.erase(it);
	loserState.hand.push_back(returned);
	exchangeLastReturnedCard_ = returned;
	exchangeLog_.push_back(ExchangeRecord{ *exchangePulledCard_, returned });

	if (exchangeRemaining_ > 0) {
		--exchangeRemaining_;
	}
	if (exchangeRemaining_ > 0) {
		exchangePulledCard_.reset();
		exchangeLastReturnedCard_.reset();
		std::shuffle(loserState.hand.begin(), loserState.hand.end(), rng_);
		phase_ = Phase::ExchangePull;
	}
	else {
		exchangeRemaining_ = 0;
		exchangeWinner_.reset();
		exchangePulledCard_.reset();
		exchangeLastReturnedCard_.reset();
		phase_ = Phase::ChooseTrump;
	}
	return Result::success();
}

PlayerObservation Game::observationFor(PlayerId viewer) const {
	PlayerObservation obs;
	obs.viewer = viewer;
	obs.mode = config_.mode;
	obs.difficulty = config_.difficulty;
	obs.specialSevens = config_.specialSevens;
	obs.exchangeEnabled = config_.exchangeEnabled;
	obs.roundNumber = roundNumber_;
	obs.totalRounds = totalRounds();
	obs.phase = phase_;
	if (trump_.has_value()) {
		obs.trump = trump_;
	}
	obs.dealer = dealer_;
	obs.caller = caller_;
	obs.quota = quota_;
	for (int i = 0; i < kPlayerCount; ++i) {
		obs.tricksWon[static_cast<std::size_t>(i)] =
			players_[static_cast<std::size_t>(i)].tricksWon;
		obs.matchScore[static_cast<std::size_t>(i)] =
			config_.mode == GameMode::Match ? matchScore_[static_cast<std::size_t>(i)] : 0;
		obs.handCounts[static_cast<std::size_t>(i)] =
			static_cast<int>(players_[static_cast<std::size_t>(i)].hand.size());
	}
	obs.hand = players_[playerIndex(viewer)].hand;
	const PlayerId opponent = otherPlayer(viewer);
	for (int i = 0; i < kStackCount; ++i) {
		const TableStack &own = players_[playerIndex(viewer)].table[static_cast<std::size_t>(i)];
		obs.ownTable[static_cast<std::size_t>(i)] = PublicStack{ own.top, own.bottom.has_value() };
		const TableStack &other = players_[playerIndex(opponent)].table[static_cast<std::size_t>(i)];
		obs.opponentTable[static_cast<std::size_t>(i)] =
			PublicStack{ other.top, other.bottom.has_value() };
	}
	obs.history = history_;
	obs.currentTrick = currentTrick_;
	obs.legalMoves = computeLegalMoves(viewer);
	obs.completedTricks = completedTricks_;
	obs.totalTricks = kTrickTotal;

	if (phase_ == Phase::AwaitLead || phase_ == Phase::AwaitFollow
		|| phase_ == Phase::TrickComplete || phase_ == Phase::RoundOver
		|| phase_ == Phase::MatchOver) {
		obs.leader = leader_;
	}
	switch (phase_) {
		case Phase::ChooseTrump:
			obs.currentActor = caller_;
			break;
		case Phase::ExchangePull:
		case Phase::ExchangeReturn:
			if (exchangeWinner_.has_value()) {
				obs.currentActor = exchangeWinner_;
			}
			break;
		case Phase::AwaitLead:
			obs.currentActor = leader_;
			break;
		case Phase::AwaitFollow:
			obs.currentActor = otherPlayer(leader_);
			break;
		default:
			break;
	}

	obs.exchangeRemaining = exchangeRemaining_;
	obs.exchangeWinner = exchangeWinner_;
	if (exchangeWinner_.has_value()) {
		obs.exchangeLoser = otherPlayer(*exchangeWinner_);
		obs.viewerIsExchangeWinner = (*exchangeWinner_ == viewer);
	}
	obs.exchangePulledCard = exchangePulledCard_;
	obs.exchangeLastReturnedCard = exchangeLastReturnedCard_;
	obs.exchangeLog = exchangeLog_;
	return obs;
}

std::optional<RoundResult> Game::roundResult() const {
	return lastRoundResult_;
}

MatchResult Game::matchResult() const {
	MatchResult result;
	result.mode = config_.mode;
	result.totalRounds = totalRounds();
	result.roundsPlayed = static_cast<int>(roundHistory_.size());
	result.score = config_.mode == GameMode::Match ? matchScore_ : std::array<int, kPlayerCount>{};
	result.rounds = roundHistory_;
	result.complete = result.roundsPlayed >= result.totalRounds;
	if (result.complete) {
		const int humanScore = result.score[playerIndex(PlayerId::Human)];
		const int botScore = result.score[playerIndex(PlayerId::Bot)];
		if (humanScore > botScore) {
			result.winner = PlayerId::Human;
		}
		else if (botScore > humanScore) {
			result.winner = PlayerId::Bot;
		}
		result.draw = !result.winner.has_value();
	}
	return result;
}

const GameConfig &Game::config() const {
	return config_;
}

Phase Game::phase() const {
	return phase_;
}

int Game::roundNumber() const {
	return roundNumber_;
}

int Game::totalRounds() const {
	return config_.mode == GameMode::Match ? config_.matchRounds : 1;
}

PlayerId Game::dealer() const {
	return dealer_;
}

PlayerId Game::caller() const {
	return caller_;
}

std::optional<Suit> Game::trump() const {
	return trump_;
}

std::optional<PlayerId> Game::currentActor() const {
	switch (phase_) {
		case Phase::AwaitLead:
			return leader_;
		case Phase::AwaitFollow:
			return otherPlayer(leader_);
		case Phase::ChooseTrump:
			return caller_;
		case Phase::ExchangePull:
		case Phase::ExchangeReturn:
			return exchangeWinner_;
		default:
			return std::nullopt;
	}
}

int Game::undealtCount() const {
	return static_cast<int>(undealt_.size());
}

int Game::exchangeRemaining() const {
	return exchangeRemaining_;
}

bool Game::checkInvariants(std::string *error) const {
	auto fail = [&](const std::string &message) {
		if (error != nullptr) {
			*error = message;
		}
		return false;
	};

	if (phase_ == Phase::Idle) {
		return true;
	}

	std::array<int, 30> zoneCount{};
	auto addCard = [&](const Card &card, const char *zone) -> bool {
		if (card.id < 0 || card.id >= static_cast<int>(zoneCount.size())) {
			return fail(std::string("Invalid card id in ") + zone);
		}
		++zoneCount[static_cast<std::size_t>(card.id)];
		return true;
	};

	for (const Card &card : undealt_) {
		if (!addCard(card, "undealt")) {
			return false;
		}
	}
	for (int p = 0; p < kPlayerCount; ++p) {
		const PlayerState &state = players_[static_cast<std::size_t>(p)];
		for (const Card &card : state.hand) {
			if (!addCard(card, "hand")) {
				return false;
			}
		}
		for (const TableStack &stack : state.table) {
			if (stack.top.has_value() && !addCard(*stack.top, "table top")) {
				return false;
			}
			if (stack.bottom.has_value() && !addCard(*stack.bottom, "table bottom")) {
				return false;
			}
		}
		if (state.tricksWon < 0 || state.tricksWon > kTrickTotal) {
			return fail("Tricks won is out of range.");
		}
	}
	if (currentTrick_.lead.has_value() && !addCard(currentTrick_.lead->card, "trick lead")) {
		return false;
	}
	if (currentTrick_.follow.has_value() && !addCard(currentTrick_.follow->card, "trick follow")) {
		return false;
	}
	for (const PlayedTrick &trick : history_) {
		if (!addCard(trick.lead.card, "history lead")
			|| !addCard(trick.follow.card, "history follow")) {
			return false;
		}
	}
	for (int i = 0; i < static_cast<int>(zoneCount.size()); ++i) {
		if (zoneCount[static_cast<std::size_t>(i)] != 1) {
			return fail("Card zone conservation failed for card id " + std::to_string(i));
		}
	}

	if (dealer_ == caller_) {
		return fail("Dealer and caller must be distinct.");
	}
	if (quota_[playerIndex(dealer_)] != 7 || quota_[playerIndex(caller_)] != 8) {
		return fail("Quota assignment is invalid.");
	}

	if (completedTricks_ != static_cast<int>(history_.size())
		|| completedTricks_ < 0 || completedTricks_ > kTrickTotal) {
		return fail("Completed trick count is inconsistent.");
	}

	int adjudicated = completedTricks_;
	if (phase_ == Phase::TrickComplete && currentTrick_.complete()) {
		++adjudicated;
	}
	if (players_[playerIndex(PlayerId::Human)].tricksWon
		+ players_[playerIndex(PlayerId::Bot)].tricksWon != adjudicated) {
		return fail("Tricks won does not match adjudicated tricks.");
	}

	const bool beforeTableDeal = phase_ == Phase::ChooseTrump
		|| phase_ == Phase::ExchangePull || phase_ == Phase::ExchangeReturn;
	for (int p = 0; p < kPlayerCount; ++p) {
		const PlayerId player = static_cast<PlayerId>(p);
		int owned = 0;
		const PlayerState &state = players_[static_cast<std::size_t>(p)];
		owned += static_cast<int>(state.hand.size());
		for (const TableStack &stack : state.table) {
			owned += stack.top.has_value() ? 1 : 0;
			owned += stack.bottom.has_value() ? 1 : 0;
		}
		if (currentTrick_.lead.has_value() && currentTrick_.lead->player == player) {
			++owned;
		}
		if (currentTrick_.follow.has_value() && currentTrick_.follow->player == player) {
			++owned;
		}
		for (const PlayedTrick &trick : history_) {
			if (trick.lead.player == player) {
				++owned;
			}
			if (trick.follow.player == player) {
				++owned;
			}
		}
		if (!beforeTableDeal && owned != kTrickTotal) {
			return fail("Player card ownership total is not 15.");
		}
	}

	switch (phase_) {
		case Phase::ChooseTrump:
			if (trump_.has_value()) {
				return fail("Trump should not be set before the call.");
			}
			if (undealt_.size() != 20) {
				return fail("Expected 20 undealt cards before the table deal.");
			}
			for (const PlayerState &state : players_) {
				if (state.hand.size() != 5) {
					return fail("Expected five private cards at trump selection.");
				}
				for (const TableStack &stack : state.table) {
					if (stack.top.has_value() || stack.bottom.has_value()) {
						return fail("Table cards exist before the trump call.");
					}
				}
			}
			if (currentTrick_.lead.has_value() || currentTrick_.follow.has_value()) {
				return fail("Trick cards exist during trump selection.");
			}
			break;
		case Phase::ExchangePull:
		case Phase::ExchangeReturn: {
			if (!exchangeWinner_.has_value() || exchangeRemaining_ <= 0) {
				return fail("Exchange state is incomplete.");
			}
			if (undealt_.size() != 20) {
				return fail("Unexpected undealt count during exchange.");
			}
			const int winnerIdx = playerIndex(*exchangeWinner_);
			const int loserIdx = playerIndex(otherPlayer(*exchangeWinner_));
			const int expectedWinner = phase_ == Phase::ExchangeReturn ? 6 : 5;
			const int expectedLoser = phase_ == Phase::ExchangeReturn ? 4 : 5;
			if (static_cast<int>(players_[winnerIdx].hand.size()) != expectedWinner
				|| static_cast<int>(players_[loserIdx].hand.size()) != expectedLoser) {
				return fail("Exchange hand sizes are inconsistent.");
			}
			if (phase_ == Phase::ExchangeReturn && !exchangePulledCard_.has_value()) {
				return fail("Missing pulled card during return.");
			}
			if (phase_ == Phase::ExchangePull && exchangePulledCard_.has_value()) {
				return fail("Unexpected pulled card during pull.");
			}
			for (const PlayerState &state : players_) {
				for (const TableStack &stack : state.table) {
					if (stack.top.has_value() || stack.bottom.has_value()) {
						return fail("Table cards exist during exchange.");
					}
				}
			}
			break;
		}
		case Phase::AwaitLead:
			if (!trump_.has_value() || !undealt_.empty()) {
				return fail("Play phase requires trump and no undealt cards.");
			}
			if (currentTrick_.lead.has_value() || currentTrick_.follow.has_value()) {
				return fail("Trick should be empty before a lead.");
			}
			if (computeLegalMoves(actorForPhase()).empty()) {
				return fail("Leader has no legal move.");
			}
			break;
		case Phase::AwaitFollow:
			if (!trump_.has_value() || !undealt_.empty()) {
				return fail("Play phase requires trump and no undealt cards.");
			}
			if (!currentTrick_.lead.has_value() || currentTrick_.follow.has_value()
				|| currentTrick_.winner.has_value()) {
				return fail("Trick state is inconsistent while awaiting a follow.");
			}
			if (currentTrick_.lead->player != leader_) {
				return fail("Lead card owner does not match the leader.");
			}
			if (computeLegalMoves(actorForPhase()).empty()) {
				return fail("Follower has no legal move.");
			}
			break;
		case Phase::TrickComplete:
			if (!trump_.has_value() || !undealt_.empty()) {
				return fail("Play phase requires trump and no undealt cards.");
			}
			if (!currentTrick_.complete()) {
				return fail("TrickComplete requires two committed cards and a winner.");
			}
			if (currentTrick_.winner != leader_) {
				return fail("Next leader should be the trick winner.");
			}
			break;
		case Phase::RoundOver:
		case Phase::MatchOver:
			if (!trump_.has_value() || !undealt_.empty() || completedTricks_ != kTrickTotal) {
				return fail("Round-over state is inconsistent.");
			}
			if (currentTrick_.lead.has_value() || currentTrick_.follow.has_value()
				|| currentTrick_.winner.has_value()) {
				return fail("Current trick should be archived at round over.");
			}
			if (!lastRoundResult_.has_value()) {
				return fail("Missing round result at round over.");
			}
			for (const PlayerState &state : players_) {
				if (!state.hand.empty()) {
					return fail("Hands must be empty at round over.");
				}
				for (const TableStack &stack : state.table) {
					if (stack.top.has_value() || stack.bottom.has_value()) {
						return fail("Tables must be empty at round over.");
					}
				}
			}
			if (players_[playerIndex(PlayerId::Human)].tricksWon
				+ players_[playerIndex(PlayerId::Bot)].tricksWon != kTrickTotal) {
				return fail("Trick totals do not sum to 15 at round over.");
			}
			if (lastRoundResult_->delta[playerIndex(PlayerId::Human)]
				+ lastRoundResult_->delta[playerIndex(PlayerId::Bot)] != 0) {
				return fail("Round deltas do not sum to zero.");
			}
			break;
		case Phase::Idle:
			break;
	}

	if (phase_ != Phase::RoundOver && phase_ != Phase::MatchOver
		&& lastRoundResult_.has_value()) {
		return fail("Round result exists before the round is over.");
	}
	if (phase_ == Phase::MatchOver
		&& (config_.mode != GameMode::Match || roundNumber_ != totalRounds())) {
		return fail("MatchOver is only valid after the final match round.");
	}
	if (config_.mode == GameMode::Match && phase_ != Phase::MatchOver) {
		for (const RoundResult &result : roundHistory_) {
			for (int i = 0; i < kPlayerCount; ++i) {
				if (result.delta[static_cast<std::size_t>(i)]
					!= result.tricks[static_cast<std::size_t>(i)]
						- result.quota[static_cast<std::size_t>(i)]) {
					return fail("Stored round delta is inconsistent.");
				}
			}
		}
	}
	return true;
}

std::string Game::debugStateString() const {
	std::ostringstream out;
	out << "phase=" << static_cast<int>(phase_)
		<< ";round=" << roundNumber_
		<< ";dealer=" << static_cast<int>(dealer_)
		<< ";caller=" << static_cast<int>(caller_)
		<< ";trump=" << (trump_.has_value() ? static_cast<int>(*trump_) : -1)
		<< ";leader=" << static_cast<int>(leader_)
		<< ";completed=" << completedTricks_
		<< ";undealt=";
	appendIds(out, undealt_);
	for (int p = 0; p < kPlayerCount; ++p) {
		const PlayerState &state = players_[static_cast<std::size_t>(p)];
		out << ";p" << p << ".hand=";
		appendIds(out, state.hand);
		out << ";p" << p << ".table=";
		for (const TableStack &stack : state.table) {
			out << "{";
			if (stack.top.has_value()) {
				out << stack.top->id;
			}
			out << "/";
			if (stack.bottom.has_value()) {
				out << stack.bottom->id;
			}
			out << "}";
		}
		out << ";p" << p << ".tricks=" << state.tricksWon;
	}
	out << ";trick=";
	if (currentTrick_.lead.has_value()) {
		out << currentTrick_.lead->card.id;
	}
	out << "/";
	if (currentTrick_.follow.has_value()) {
		out << currentTrick_.follow->card.id;
	}
	out << "/";
	if (currentTrick_.winner.has_value()) {
		out << static_cast<int>(*currentTrick_.winner);
	}
	out << ";history=";
	for (const PlayedTrick &trick : history_) {
		out << "(" << trick.lead.card.id << "," << trick.follow.card.id
			<< "," << static_cast<int>(trick.winner) << ")";
	}
	out << ";score=" << matchScore_[0] << "," << matchScore_[1]
		<< ";exchange=" << exchangeRemaining_ << ","
		<< (exchangeWinner_.has_value() ? static_cast<int>(*exchangeWinner_) : -1)
		<< ","
		<< (exchangePulledCard_.has_value() ? exchangePulledCard_->id : -1);
	return out.str();
}

}
