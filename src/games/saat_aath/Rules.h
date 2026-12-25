#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "Types.h"

namespace SoftCardDeck::SaatAath::Rules {

const std::vector<Card> &fullDeck();
const Card *cardById(CardId id);
const std::array<Suit, 4> &allSuits();
bool isValidSuit(Suit suit);

std::string suitName(Suit suit);
std::string rankName(Rank rank);
std::string cardName(const Card &card);

bool isSpecialSeven(const Card &card, bool specialSevens);
int rankStrength(const Card &card, bool specialSevens);
Suit effectiveSuit(const Card &card, Suit trump, bool specialSevens);
bool isTrump(const Card &card, Suit trump, bool specialSevens);

PlayerId trickWinner(const Card &lead, PlayerId leadPlayer,
	const Card &follow, PlayerId followPlayer,
	Suit trump, bool specialSevens);

PlayerId trickWinner(const TrickCard &lead, const TrickCard &follow,
	Suit trump, bool specialSevens);

bool followsEffectiveSuit(const Card &card, const Card &lead,
	Suit trump, bool specialSevens);

RoundResult scoreRound(int roundNumber, PlayerId dealer,
	int humanTricks, int botTricks);

}
