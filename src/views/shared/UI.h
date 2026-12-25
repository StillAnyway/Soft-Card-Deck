#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "AssetCache.h"

namespace SoftCardDeck::UI {

enum class Align {
	Left,
	Center,
	Right
};

bool contains(const sf::FloatRect &rect, sf::Vector2f point);
float textWidth(const AssetCache &assets, const std::string &text,
	unsigned characterSize, bool bold = false);
void drawText(sf::RenderTarget &target, const AssetCache &assets,
	const std::string &text, unsigned characterSize, float x, float y,
	sf::Color color, Align align = Align::Left, bool bold = false);
void drawTextCentered(sf::RenderTarget &target, const AssetCache &assets,
	const std::string &text, unsigned characterSize, float centerX, float centerY,
	sf::Color color, bool bold = false);
std::vector<std::string> wrapLines(const AssetCache &assets, const std::string &text,
	unsigned characterSize, float maxWidth, bool bold = false);
float drawWrappedText(sf::RenderTarget &target, const AssetCache &assets,
	const std::string &text, unsigned characterSize, float x, float y,
	float maxWidth, float lineHeight, sf::Color color, bool bold = false);
void drawPanel(sf::RenderTarget &target, const sf::FloatRect &rect,
	sf::Color fill, sf::Color outline, float thickness = 1.0f);
void drawButton(sf::RenderTarget &target, const AssetCache &assets,
	const sf::FloatRect &rect, const std::string &label, bool hovered,
	bool selected = false, bool enabled = true, bool primary = false,
	unsigned fontSize = 22);

}
