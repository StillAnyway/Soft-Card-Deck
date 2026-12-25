#include "Rules.h"

#include <algorithm>
#include <utility>

namespace SoftCardDeck::SaatAath::Rules {

namespace {

std::vector<Card> makeDeck() {
	std::vector<Card> deck;
	const Suit suits[] = { Suit::HEARTS, Suit::SPADES, Suit::CLUBS, Suit::DIAMONDS };
	const Rank fullRanks[] = {
		Rank::ACE, Rank::KING, Rank::QUEEN, Rank::JACK, Rank::TEN,
		Rank::NINE, Rank::EIGHT, Rank::SEVEN
	};
	const Rank shortRanks[] = {
		Rank::ACE, Rank::KING, Rank::QUEEN, Rank::JACK, Rank::TEN,
		Rank::NINE, Rank::EIGHT
	};

	int id = 0;
	for (Suit suit : suits) {
		const bool hasSeven = suit == Suit::HEARTS || suit == Suit::SPADES;
		if (hasSeven) {
			for (Rank rank : fullRanks) {
				deck.push_back(Card{ id++, rank, suit });
			}
		}
		else {
			for (Rank rank : shortRanks) {
				deck.push_back(Card{ id++, rank, suit });
			}
		}
	}
	return deck;
}

int ordinaryRankStrength(Rank rank) {
	switch (rank) {
		case Rank::ACE: return 14;
		case Rank::KING: return 13;
		case Rank::QUEEN: return 12;
		case Rank::JACK: return 11;
		case Rank::TEN: return 10;
		case Rank::NINE: return 9;
		case Rank::EIGHT: return 8;
		case Rank::SEVEN: return 7;
		case Rank::SIX: return 6;
		case Rank::FIVE: return 5;
		case Rank::FOUR: return 4;
		case Rank::THREE: return 3;
		case Rank::TWO: return 2;
	}
	return 0;
}

}

const std::vector<Card> &fullDeck() {
	static const std::vector<Card> deck = makeDeck();
	return deck;
}

const Card *cardById(CardId id) {
	const auto &deck = fullDeck();
	for (const Card &card : deck) {
		if (card.id == id) {
			return &card;
		}
	}
	return nullptr;
}

const std::array<Suit, 4> &allSuits() {
	static const std::array<Suit, 4> suits = {
		Suit::HEARTS, Suit::SPADES, Suit::CLUBS, Suit::DIAMONDS
	};
	return suits;
}

bool isValidSuit(Suit suit) {
	return suit == Suit::HEARTS || suit == Suit::SPADES
		|| suit == Suit::CLUBS || suit == Suit::DIAMONDS;
}

std::string suitName(Suit suit) {
	switch (suit) {
		case Suit::HEARTS: return "Hearts";
		case Suit::SPADES: return "Spades";
		case Suit::CLUBS: return "Clubs";
		case Suit::DIAMONDS: return "Diamonds";
	}
	return "Unknown";
}

std::string rankName(Rank rank) {
	switch (rank) {
		case Rank::ACE: return "A";
		case Rank::TWO: return "2";
		case Rank::THREE: return "3";
		case Rank::FOUR: return "4";
		case Rank::FIVE: return "5";
		case Rank::SIX: return "6";
		case Rank::SEVEN: return "7";
		case Rank::EIGHT: return "8";
		case Rank::NINE: return "9";
		case Rank::TEN: return "10";
		case Rank::JACK: return "J";
		case Rank::QUEEN: return "Q";
		case Rank::KING: return "K";
	}
	return "?";
}

std::string cardName(const Card &card) {
	return rankName(card.rank) + " of " + suitName(card.suit);
}

bool isSpecialSeven(const Card &card, bool specialSevens) {
	return specialSevens && card.rank == Rank::SEVEN
		&& (card.suit == Suit::HEARTS || card.suit == Suit::SPADES);
}

int rankStrength(const Card &card, bool specialSevens) {
	if (isSpecialSeven(card, specialSevens)) {
		return card.suit == Suit::HEARTS ? 16 : 15;
	}
	return ordinaryRankStrength(card.rank);
}

Suit effectiveSuit(const Card &card, Suit trump, bool specialSevens) {
	if (isSpecialSeven(card, specialSevens)) {
		return trump;
	}
	return card.suit;
}

bool isTrump(const Card &card, Suit trump, bool specialSevens) {
	return effectiveSuit(card, trump, specialSevens) == trump;
}

PlayerId trickWinner(const Card &lead, PlayerId leadPlayer,
	const Card &follow, PlayerId followPlayer,
	Suit trump, bool specialSevens) {
	const Suit leadSuit = effectiveSuit(lead, trump, specialSevens);
	const Suit followSuit = effectiveSuit(follow, trump, specialSevens);

	if (leadSuit == followSuit) {
		const int leadStrength = rankStrength(lead, specialSevens);
		const int followStrength = rankStrength(follow, specialSevens);
		return followStrength > leadStrength ? followPlayer : leadPlayer;
	}
	if (isTrump(follow, trump, specialSevens)) {
		return followPlayer;
	}
	return leadPlayer;
}

PlayerId trickWinner(const TrickCard &lead, const TrickCard &follow,
	Suit trump, bool specialSevens) {
	return trickWinner(lead.card, lead.player, follow.card, follow.player,
		trump, specialSevens);
}

bool followsEffectiveSuit(const Card &card, const Card &lead,
	Suit trump, bool specialSevens) {
	return effectiveSuit(card, trump, specialSevens)
		== effectiveSuit(lead, trump, specialSevens);
}

RoundResult scoreRound(int roundNumber, PlayerId dealer,
	int humanTricks, int botTricks) {
	RoundResult result;
	result.roundNumber = roundNumber;
	result.dealer = dealer;
	result.caller = otherPlayer(dealer);
	result.tricks[playerIndex(PlayerId::Human)] = humanTricks;
	result.tricks[playerIndex(PlayerId::Bot)] = botTricks;
	result.quota.fill(8);
	result.quota[playerIndex(dealer)] = 7;
	for (int i = 0; i < kPlayerCount; ++i) {
		result.delta[i] = result.tricks[i] - result.quota[i];
	}
	const int humanDelta = result.delta[playerIndex(PlayerId::Human)];
	const int botDelta = result.delta[playerIndex(PlayerId::Bot)];
	if (humanDelta > 0) {
		result.winner = PlayerId::Human;
	}
	else if (botDelta > 0) {
		result.winner = PlayerId::Bot;
	}
	result.draw = !result.winner.has_value();
	return result;
}

}
