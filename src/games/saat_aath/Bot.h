#pragma once

#include <cstdint>
#include <optional>
#include <random>

#include "Types.h"

namespace SoftCardDeck::SaatAath {

class Bot {
public:
	explicit Bot(std::optional<std::uint32_t> seed = std::nullopt,
		std::optional<Difficulty> difficultyOverride = std::nullopt);
	void reseed(std::optional<std::uint32_t> seed = std::nullopt);
	void setDifficultyOverride(std::optional<Difficulty> difficultyOverride);

	Suit chooseTrump(const PlayerObservation &obs);
	int chooseExchangePullSlot(const PlayerObservation &obs);
	CardId chooseExchangeReturn(const PlayerObservation &obs);
	Move chooseMove(const PlayerObservation &obs);

private:
	Difficulty difficultyFor(const PlayerObservation &obs) const;

	std::mt19937 rng_;
	std::optional<Difficulty> difficultyOverride_;
};

}
