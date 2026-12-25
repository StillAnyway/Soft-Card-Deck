#include <SFML/Graphics.hpp>

#include "views/App/App.h"

namespace {

constexpr float kLogicalWidth = 1200.0f;
constexpr float kLogicalHeight = 850.0f;

void updateLetterboxView(sf::View &view, unsigned width, unsigned height) {
	if (width == 0 || height == 0) {
		return;
	}
	const float windowRatio = static_cast<float>(width) / static_cast<float>(height);
	const float viewRatio = kLogicalWidth / kLogicalHeight;
	if (windowRatio > viewRatio) {
		const float viewportWidth = viewRatio / windowRatio;
		view.setViewport(sf::FloatRect((1.0f - viewportWidth) / 2.0f, 0.0f, viewportWidth, 1.0f));
	}
	else {
		const float viewportHeight = windowRatio / viewRatio;
		view.setViewport(sf::FloatRect(0.0f, (1.0f - viewportHeight) / 2.0f, 1.0f, viewportHeight));
	}
}

}

int main() {
	sf::RenderWindow window(sf::VideoMode(1200, 850),
		"Soft Card Deck - Saat Aath (7-8)", sf::Style::Default);
	window.setFramerateLimit(60);
	window.setKeyRepeatEnabled(false);

	sf::View view(sf::FloatRect(0.0f, 0.0f, kLogicalWidth, kLogicalHeight));
	window.setView(view);

	SoftCardDeck::App app;
	sf::Clock clock;

	while (window.isOpen()) {
		sf::Event event;
		while (window.pollEvent(event)) {
			if (event.type == sf::Event::Closed) {
				window.close();
				break;
			}
			if (event.type == sf::Event::Resized) {
				updateLetterboxView(view, event.size.width, event.size.height);
				window.setView(view);
			}
			const sf::Vector2f mouse = window.mapPixelToCoords(
				sf::Mouse::getPosition(window), view);
			app.handleEvent(event, mouse);
			if (app.consumeQuit()) {
				window.close();
				break;
			}
		}
		if (!window.isOpen()) {
			break;
		}

		const float deltaSeconds = clock.restart().asSeconds();
		app.update(deltaSeconds);

		window.setView(view);
		const sf::Vector2f mouse = window.mapPixelToCoords(
			sf::Mouse::getPosition(window), view);
		window.clear(sf::Color(3, 10, 8));
		app.render(window, mouse);
		window.display();
	}
	return 0;
}
