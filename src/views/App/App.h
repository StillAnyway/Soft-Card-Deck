#pragma once

#include <SFML/Graphics.hpp>

#include "views/Sandbox/SandboxScreen.h"
#include "views/SaatAath/SaatAathView.h"
#include "views/shared/AssetCache.h"

namespace SoftCardDeck {

class App {
public:
	App();

	void handleEvent(const sf::Event &event, sf::Vector2f mouse);
	void update(float deltaSeconds);
	void render(sf::RenderWindow &window, sf::Vector2f mouse);
	bool consumeQuit();

private:
	enum class Screen {
		MainMenu,
		Rules,
		SaatAath,
		Sandbox
	};

	void handleMenuClick(sf::Vector2f mouse);
	void renderMenu(sf::RenderTarget &window, sf::Vector2f mouse);
	sf::FloatRect menuRect(int index) const;

	AssetCache &assets_;
	SaatAathView saatAath_;
	SandboxScreen sandbox_;
	Screen screen_ = Screen::MainMenu;
	Screen rulesReturn_ = Screen::MainMenu;
	bool quitRequested_ = false;
};

}
