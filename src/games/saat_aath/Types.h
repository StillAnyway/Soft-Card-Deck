#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../constants/Card_Constants.h"

namespace SoftCardDeck::SaatAath {

using CardId = int;

enum class PlayerId : int {
	Human = 0,
	Bot = 1
};

constexpr int kPlayerCount = 2;
constexpr int kTrickTotal = 15;
constexpr int kStackCount = 5;
constexpr int kMatchRounds = 4;

inline constexpr int playerIndex(PlayerId player) {
	return static_cast<int>(player);
}

inline constexpr PlayerId otherPlayer(PlayerId player) {
	return player == PlayerId::Human ? PlayerId::Bot : PlayerId::Human;
}

enum class GameMode {
	QuickGame,
	Match
};

enum class Difficulty {
	Easy,
	Normal
};

enum class Phase {
	Idle,
	ExchangePull,
	ExchangeReturn,
	ChooseTrump,
	AwaitLead,
	AwaitFollow,
	TrickComplete,
	RoundOver,
	MatchOver
};

struct GameConfig {
	GameMode mode = GameMode::QuickGame;
	Difficulty difficulty = Difficulty::Normal;
	bool specialSevens = true;
	bool exchangeEnabled = true;
	int matchRounds = kMatchRounds;
};

struct Card {
	CardId id = -1;
	Rank rank = Rank::ACE;
	Suit suit = Suit::HEARTS;

	bool operator==(const Card &other) const {
		return id == other.id;
	}

	bool operator!=(const Card &other) const {
		return !(*this == other);
	}
};

struct CardSource {
	enum class Kind {
		Hand,
		Table
	};

	Kind kind = Kind::Hand;
	int stackIndex = -1;

	bool operator==(const CardSource &other) const {
		return kind == other.kind && stackIndex == other.stackIndex;
	}
};

struct Move {
	PlayerId player = PlayerId::Human;
	CardId cardId = -1;
	CardSource source;

	bool operator==(const Move &other) const {
		return player == other.player && cardId == other.cardId && source == other.source;
	}
};

struct TableStack {
	std::optional<Card> top;
	std::optional<Card> bottom;
};

struct PlayerState {
	std::vector<Card> hand;
	std::array<TableStack, kStackCount> table;
	int tricksWon = 0;
};

struct TrickCard {
	PlayerId player = PlayerId::Human;
	Card card;
	CardSource source;
};

struct Trick {
	std::optional<TrickCard> lead;
	std::optional<TrickCard> follow;
	std::optional<PlayerId> winner;

	bool complete() const {
		return lead.has_value() && follow.has_value() && winner.has_value();
	}
};

struct PlayedTrick {
	TrickCard lead;
	TrickCard follow;
	PlayerId winner = PlayerId::Human;
};

struct RoundResult {
	int roundNumber = 1;
	PlayerId dealer = PlayerId::Human;
	PlayerId caller = PlayerId::Bot;
	std::array<int, kPlayerCount> tricks{};
	std::array<int, kPlayerCount> quota{};
	std::array<int, kPlayerCount> delta{};
	std::optional<PlayerId> winner;
	bool draw = false;
};

struct MatchResult {
	GameMode mode = GameMode::QuickGame;
	int totalRounds = 1;
	int roundsPlayed = 0;
	bool complete = false;
	std::array<int, kPlayerCount> score{};
	std::vector<RoundResult> rounds;
	std::optional<PlayerId> winner;
	bool draw = false;
};

struct PublicStack {
	std::optional<Card> top;
	bool hasCovered = false;
};

struct ExchangeRecord {
	Card taken;
	Card returned;
};

struct PlayerObservation {
	PlayerId viewer = PlayerId::Human;
	GameMode mode = GameMode::QuickGame;
	Difficulty difficulty = Difficulty::Normal;
	bool specialSevens = true;
	bool exchangeEnabled = true;
	int roundNumber = 1;
	int totalRounds = 1;
	Phase phase = Phase::Idle;
	std::optional<Suit> trump;
	PlayerId dealer = PlayerId::Human;
	PlayerId caller = PlayerId::Bot;
	std::optional<PlayerId> leader;
	std::optional<PlayerId> currentActor;
	std::array<int, kPlayerCount> quota{};
	std::array<int, kPlayerCount> tricksWon{};
	std::array<int, kPlayerCount> matchScore{};
	std::array<int, kPlayerCount> handCounts{};
	std::vector<Card> hand;
	std::array<PublicStack, kStackCount> ownTable;
	std::array<PublicStack, kStackCount> opponentTable;
	std::vector<PlayedTrick> history;
	Trick currentTrick;
	std::vector<Move> legalMoves;
	int completedTricks = 0;
	int totalTricks = kTrickTotal;
	int exchangeRemaining = 0;
	std::optional<PlayerId> exchangeWinner;
	std::optional<PlayerId> exchangeLoser;
	bool viewerIsExchangeWinner = false;
	std::optional<Card> exchangePulledCard;
	std::optional<Card> exchangeLastReturnedCard;
	std::vector<ExchangeRecord> exchangeLog;
};

struct Result {
	bool ok = true;
	std::string error;

	static Result success() {
		return Result{true, ""};
	}

	static Result failure(const std::string &message) {
		return Result{false, message};
	}
};

}
