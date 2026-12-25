#include "SandboxScreen.h"

#include "../shared/AssetCache.h"
#include "../shared/UI.h"

namespace SoftCardDeck {

namespace {

std::deque<CardModel> makeCards1() {
	return {
		CardModel(Rank::JACK, Suit::DIAMONDS),
		CardModel(Rank::QUEEN, Suit::DIAMONDS),
		CardModel(Rank::KING, Suit::DIAMONDS),
		CardModel(Rank::ACE, Suit::DIAMONDS)
	};
}

std::deque<CardModel> makeCards2() {
	return {
		CardModel(Rank::TWO, Suit::SPADES),
		CardModel(Rank::THREE, Suit::SPADES),
		CardModel(Rank::FOUR, Suit::SPADES),
		CardModel(Rank::FIVE, Suit::HEARTS),
		CardModel(Rank::SIX, Suit::HEARTS)
	};
}

std::deque<CardModel> makeCards3() {
	return {
		CardModel(Rank::SEVEN, Suit::HEARTS),
		CardModel(Rank::EIGHT, Suit::CLUBS),
		CardModel(Rank::NINE, Suit::CLUBS),
		CardModel(Rank::TEN, Suit::CLUBS)
	};
}

sf::FloatRect backRect() {
	return sf::FloatRect(24.0f, 12.0f, 96.0f, 36.0f);
}

}

SandboxScreen::SandboxScreen()
	: cards1_(makeCards1()),
	  cards2_(makeCards2()),
	  cards3_(makeCards3()),
	  facedUpDeck_(cards1_),
	  facedDownDeck_(cards2_),
	  removedDeck_(cards3_),
	  board_(&facedUpDeck_, &facedDownDeck_, &removedDeck_),
	  boardView_(board_) {}

bool SandboxScreen::consumeRequestMenu() {
	const bool requested = requestMenu_;
	requestMenu_ = false;
	return requested;
}

void SandboxScreen::handleEvent(const sf::Event &event, sf::Vector2f mouse) {
	if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
		requestMenu_ = true;
		return;
	}
	if (event.type == sf::Event::MouseButtonPressed
		&& event.mouseButton.button == sf::Mouse::Left
		&& UI::contains(backRect(), mouse)) {
		requestMenu_ = true;
		return;
	}
	if (event.type != sf::Event::KeyPressed) {
		return;
	}
	switch (event.key.code) {
		case sf::Keyboard::Right:
			if (facedUpDeck_.size() > 0) {
				facedUpDeck_.next_card();
			}
			break;
		case sf::Keyboard::Left:
			if (facedUpDeck_.size() > 0) {
				facedUpDeck_.previous_card();
			}
			break;
		case sf::Keyboard::F:
			if (facedUpDeck_.size() > 0) {
				facedUpDeck_.current_card().flip();
			}
			break;
		case sf::Keyboard::O:
			if (facedUpDeck_.size() > 0) {
				facedUpDeck_.flip_deck();
			}
			break;
		case sf::Keyboard::Enter:
			if (facedDownDeck_.size() > 0) {
				facedDownDeck_.current_card().flip();
				facedDownDeck_.move_current_card_to(facedUpDeck_);
			}
			break;
		case sf::Keyboard::R:
			if (facedUpDeck_.size() > 0) {
				facedUpDeck_.move_current_card_to(removedDeck_);
			}
			break;
		case sf::Keyboard::S:
			facedDownDeck_.shuffle();
			facedUpDeck_.shuffle();
			break;
		case sf::Keyboard::M:
			if (facedUpDeck_.size() > 0) {
				facedUpDeck_.current_card().flip();
				facedUpDeck_.move_current_card_to(facedDownDeck_);
			}
			break;
		case sf::Keyboard::X:
			while (removedDeck_.size() > 0) {
				removedDeck_.move_current_card_to(facedUpDeck_);
			}
			break;
		default:
			break;
	}
}

void SandboxScreen::render(sf::RenderWindow &window, sf::Vector2f mouse) {
	AssetCache &assets = sharedAssetCache();
	sf::RectangleShape table(sf::Vector2f(1200.0f, 850.0f));
	table.setFillColor(sf::Color(0, 125, 0));
	window.draw(table);

	boardView_.display_board(100.0f, 250.0f, &window);

	sf::RectangleShape bar(sf::Vector2f(1200.0f, 56.0f));
	bar.setFillColor(sf::Color(7, 26, 20, 232));
	window.draw(bar);
	const bool backHovered = UI::contains(backRect(), mouse);
	UI::drawButton(window, assets, backRect(), "Back", backHovered, false, true, false, 17);
	UI::drawText(window, assets, "Card Sandbox (original)", 24, 140.0f, 15.0f,
		sf::Color(250, 238, 202), UI::Align::Left, true);
	UI::drawText(window, assets,
		"Arrow Left/Right: browse faced-up deck   |   F: flip current   |   O: flip deck   |   "
		"Enter: down to up   |   M: up to down   |   R: remove   |   X: restore removed   |   S: shuffle",
		15, 600.0f, 784.0f, sf::Color(246, 246, 232), UI::Align::Center, false);
	UI::drawText(window, assets,
		"Faced-up fan is the main sandbox deck; the compact stack is the faced-down deck. "
		"Removed cards are restored with X.",
		15, 600.0f, 812.0f, sf::Color(224, 236, 224), UI::Align::Center, false);
}

}
