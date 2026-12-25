#include "App.h"

#include <array>
#include <cmath>
#include <string>

#include "views/SaatAath/RulesPage.h"
#include "views/shared/UI.h"

namespace SoftCardDeck {

namespace {

void drawMenuCard(sf::RenderTarget &window, AssetCache &assets,
	const SaatAath::Card &card, sf::FloatRect rect, float rotation) {
	const sf::Texture *texture = assets.cardTexture(card);
	if (texture == nullptr) {
		sf::RectangleShape shape(sf::Vector2f(rect.width, rect.height));
		shape.setPosition(rect.left, rect.top);
		shape.setFillColor(sf::Color(246, 240, 225));
		shape.setOutlineColor(sf::Color(35, 42, 40));
		shape.setOutlineThickness(1.5f);
		window.draw(shape);
		UI::drawTextCentered(window, assets, SaatAath::Rules::rankName(card.rank), 22,
			rect.left + rect.width / 2.0f, rect.top + rect.height * 0.38f,
			sf::Color(30, 34, 34), true);
		UI::drawTextCentered(window, assets, SaatAath::Rules::suitName(card.suit), 12,
			rect.left + rect.width / 2.0f, rect.top + rect.height * 0.7f,
			sf::Color(30, 34, 34), false);
		return;
	}
	sf::Sprite sprite(*texture);
	const sf::Vector2u size = texture->getSize();
	if (size.x > 0 && size.y > 0) {
		sprite.setScale(rect.width / static_cast<float>(size.x),
			rect.height / static_cast<float>(size.y));
	}
	sprite.setOrigin(rect.width / 2.0f, rect.height / 2.0f);
	sprite.setPosition(rect.left + rect.width / 2.0f, rect.top + rect.height / 2.0f);
	sprite.setRotation(rotation);
	window.draw(sprite);
}

const SaatAath::Card &findCard(Rank rank, Suit suit) {
	for (const SaatAath::Card &card : SaatAath::Rules::fullDeck()) {
		if (card.rank == rank && card.suit == suit) {
			return card;
		}
	}
	return SaatAath::Rules::fullDeck().front();
}

}

App::App()
	: assets_(sharedAssetCache()), saatAath_(assets_), sandbox_() {}

bool App::consumeQuit() {
	const bool requested = quitRequested_;
	quitRequested_ = false;
	return requested;
}

sf::FloatRect App::menuRect(int index) const {
	return sf::FloatRect(420.0f, 392.0f + static_cast<float>(index) * 68.0f, 360.0f, 54.0f);
}

void App::handleMenuClick(sf::Vector2f mouse) {
	for (int i = 0; i < 4; ++i) {
		if (!UI::contains(menuRect(i), mouse)) {
			continue;
		}
		switch (i) {
			case 0:
				saatAath_.openSetup();
				screen_ = Screen::SaatAath;
				break;
			case 1:
				screen_ = Screen::Sandbox;
				break;
			case 2:
				rulesReturn_ = Screen::MainMenu;
				screen_ = Screen::Rules;
				break;
			case 3:
				quitRequested_ = true;
				break;
			default:
				break;
		}
		return;
	}
}

void App::handleEvent(const sf::Event &event, sf::Vector2f mouse) {
	if (screen_ == Screen::MainMenu) {
		if (event.type == sf::Event::MouseButtonPressed
			&& event.mouseButton.button == sf::Mouse::Left) {
			handleMenuClick(mouse);
		}
		return;
	}
	if (screen_ == Screen::Rules) {
		if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
			screen_ = rulesReturn_;
			return;
		}
		if (event.type == sf::Event::MouseButtonPressed
			&& event.mouseButton.button == sf::Mouse::Left
			&& SaatAathUI::isRulesBackButton(mouse)) {
			screen_ = rulesReturn_;
		}
		return;
	}
	if (screen_ == Screen::SaatAath) {
		saatAath_.handleEvent(event, mouse);
		if (saatAath_.consumeRequestMenu()) {
			screen_ = Screen::MainMenu;
		}
		return;
	}
	if (screen_ == Screen::Sandbox) {
		sandbox_.handleEvent(event, mouse);
		if (sandbox_.consumeRequestMenu()) {
			screen_ = Screen::MainMenu;
		}
	}
}

void App::update(float deltaSeconds) {
	if (screen_ == Screen::SaatAath) {
		saatAath_.update(deltaSeconds);
	}
}

void App::renderMenu(sf::RenderTarget &window, sf::Vector2f mouse) {
	sf::RectangleShape background(sf::Vector2f(1200.0f, 850.0f));
	background.setFillColor(sf::Color(13, 48, 35));
	window.draw(background);
	sf::RectangleShape glow(sf::Vector2f(1040.0f, 700.0f));
	glow.setPosition(80.0f, 76.0f);
	glow.setFillColor(sf::Color(20, 68, 49));
	glow.setOutlineColor(sf::Color(52, 102, 76));
	glow.setOutlineThickness(1.5f);
	window.draw(glow);

	UI::drawTextCentered(window, assets_, "SOFT CARD DECK", 46, 600.0f, 126.0f,
		sf::Color(250, 238, 202), true);
	UI::drawTextCentered(window, assets_, "Saat Aath (7-8)   |   Card Sandbox", 22,
		600.0f, 178.0f, sf::Color(184, 208, 190), false);

	std::array<SaatAath::Card, 5> fan = {
		findCard(Rank::ACE, Suit::HEARTS),
		findCard(Rank::SEVEN, Suit::HEARTS),
		findCard(Rank::SEVEN, Suit::SPADES),
		findCard(Rank::ACE, Suit::SPADES),
		findCard(Rank::KING, Suit::CLUBS)
	};
	const std::array<float, 5> angles = { -14.0f, -7.0f, 0.0f, 7.0f, 14.0f };
	const std::array<float, 5> yOffsets = { 14.0f, 4.0f, -4.0f, 4.0f, 14.0f };
	for (int i = 0; i < 5; ++i) {
		const sf::FloatRect rect(376.0f + static_cast<float>(i) * 94.0f,
			230.0f + yOffsets[static_cast<std::size_t>(i)], 96.0f, 137.0f);
		drawMenuCard(window, assets_, fan[static_cast<std::size_t>(i)], rect,
			angles[static_cast<std::size_t>(i)]);
	}

	const char *labels[4] = {
		"Play 7-8", "Card Sandbox", "Rules / How to Play", "Quit"
	};
	for (int i = 0; i < 4; ++i) {
		const sf::FloatRect rect = menuRect(i);
		UI::drawButton(window, assets_, rect, labels[i], UI::contains(rect, mouse),
			false, true, i == 0, 23);
	}
	UI::drawTextCentered(window, assets_,
		"Offline desktop card table  |  Mouse controls for 7-8  |  Keyboard sandbox preserved",
		15, 600.0f, 790.0f, sf::Color(166, 192, 174), false);
	if (assets_.hasFont() && !assets_.assetRoot().empty()) {
		UI::drawTextCentered(window, assets_, "Assets: " + assets_.assetRoot(), 12,
			600.0f, 818.0f, sf::Color(116, 146, 126), false);
	}
}

void App::render(sf::RenderWindow &window, sf::Vector2f mouse) {
	switch (screen_) {
		case Screen::MainMenu:
			renderMenu(window, mouse);
			break;
		case Screen::Rules:
			SaatAathUI::drawRulesPage(window, assets_, nullptr, mouse);
			break;
		case Screen::SaatAath:
			saatAath_.render(window, mouse);
			break;
		case Screen::Sandbox:
			sandbox_.render(window, mouse);
			break;
	}
}

}
