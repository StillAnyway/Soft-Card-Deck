#pragma once

#include <SFML/Graphics.hpp>
#include <deque>

#include "../../models/Board/Board.h"
#include "../../models/Card/Card.h"
#include "../../models/Deck/Deck.h"
#include "../../views/Board/Board.h"

namespace SoftCardDeck {

class SandboxScreen {
public:
	SandboxScreen();

	void handleEvent(const sf::Event &event, sf::Vector2f mouse);
	void render(sf::RenderWindow &window, sf::Vector2f mouse);
	bool consumeRequestMenu();

private:
	std::deque<CardModel> cards1_;
	std::deque<CardModel> cards2_;
	std::deque<CardModel> cards3_;
	DeckModel facedUpDeck_;
	DeckModel facedDownDeck_;
	DeckModel removedDeck_;
	BoardModel board_;
	BoardView boardView_;
	bool requestMenu_ = false;
};

}
