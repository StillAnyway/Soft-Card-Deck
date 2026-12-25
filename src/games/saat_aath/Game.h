#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "Rules.h"
#include "Types.h"

namespace SoftCardDeck::SaatAath {

class Game {
public:
	Result startGame(const GameConfig &config,
		std::optional<std::uint32_t> seed = std::nullopt,
		std::optional<PlayerId> firstDealer = std::nullopt);

	Result startGameWithDeck(const GameConfig &config,
		const std::vector<CardId> &deckOrder,
		std::optional<PlayerId> firstDealer = std::nullopt,
		std::optional<std::uint32_t> seed = std::nullopt);

	Result startNextRound();
	Result restartGame(std::optional<std::uint32_t> seed = std::nullopt,
		std::optional<PlayerId> firstDealer = std::nullopt);

	Result acknowledgeRound();

	Result chooseTrump(PlayerId actor, Suit suit);
	std::vector<Move> legalMoves(PlayerId actor) const;
	Result play(PlayerId actor, const Move &move);
	Result advanceAfterTrick();

	Result pullCard(PlayerId actor, int anonymousSlot);
	Result returnCard(PlayerId actor, CardId cardId);

	PlayerObservation observationFor(PlayerId viewer) const;
	std::optional<RoundResult> roundResult() const;
	MatchResult matchResult() const;

	const GameConfig &config() const;
	Phase phase() const;
	int roundNumber() const;
	int totalRounds() const;
	PlayerId dealer() const;
	PlayerId caller() const;
	std::optional<Suit> trump() const;
	std::optional<PlayerId> currentActor() const;
	int undealtCount() const;
	int exchangeRemaining() const;

	bool checkInvariants(std::string *error = nullptr) const;
	std::string debugStateString() const;

private:
	std::array<PlayerState, kPlayerCount> &players();
	const std::array<PlayerState, kPlayerCount> &players() const;

	Result startRoundSetup(int owedExchanges, std::optional<PlayerId> exchangeWinner,
		const std::vector<CardId> *fixedDeckOrder = nullptr);
	void clearRoundState();
	void dealPrivateCards(std::vector<Card> &deck);
	void dealTableCards();
	Card takeUndealt();
	void finalizeRound();
	std::vector<Move> computeLegalMoves(PlayerId actor) const;
	bool ownsCardFromSource(PlayerId actor, const Move &move) const;
	void removeCardForMove(PlayerId actor, const Move &move);
	void revealPendingBottoms();
	PlayerId actorForPhase() const;
	std::uint32_t drawRandomSeed();

	GameConfig config_;
	std::mt19937 rng_;
	std::optional<std::uint32_t> initialSeed_;
	std::array<PlayerState, kPlayerCount> players_;
	std::vector<Card> undealt_;
	std::array<int, kPlayerCount> quota_{};
	PlayerId dealer_ = PlayerId::Human;
	PlayerId caller_ = PlayerId::Bot;
	std::optional<Suit> trump_;
	Phase phase_ = Phase::Idle;
	PlayerId leader_ = PlayerId::Bot;
	Trick currentTrick_;
	std::vector<PlayedTrick> history_;
	int completedTricks_ = 0;
	int roundNumber_ = 0;

	std::vector<RoundResult> roundHistory_;
	std::array<int, kPlayerCount> matchScore_{};
	std::optional<RoundResult> lastRoundResult_;

	int exchangeRemaining_ = 0;
	std::optional<PlayerId> exchangeWinner_;
	std::optional<Card> exchangePulledCard_;
	std::optional<Card> exchangeLastReturnedCard_;
	std::vector<ExchangeRecord> exchangeLog_;
};

}
