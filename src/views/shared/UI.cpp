#include "UI.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace SoftCardDeck::UI {

namespace {

const sf::Font *chooseFont(const AssetCache &assets, bool bold) {
	return bold ? assets.boldFont() : assets.font();
}

sf::Text makeText(const AssetCache &assets, const std::string &text,
	unsigned characterSize, sf::Color color, bool bold) {
	sf::Text result;
	const sf::Font *font = chooseFont(assets, bold);
	if (font != nullptr) {
		result.setFont(*font);
	}
	result.setString(text);
	result.setCharacterSize(characterSize);
	result.setFillColor(color);
	return result;
}

std::vector<std::string> splitParagraphs(const std::string &text) {
	std::vector<std::string> paragraphs;
	std::string current;
	std::istringstream stream(text);
	while (std::getline(stream, current)) {
		paragraphs.push_back(current);
	}
	if (text.empty()) {
		paragraphs.push_back("");
	}
	return paragraphs;
}

}

bool contains(const sf::FloatRect &rect, sf::Vector2f point) {
	return rect.contains(point);
}

float textWidth(const AssetCache &assets, const std::string &text,
	unsigned characterSize, bool bold) {
	if (!assets.hasFont()) {
		return static_cast<float>(text.size()) * static_cast<float>(characterSize) * 0.55f;
	}
	sf::Text object = makeText(assets, text, characterSize, sf::Color::White, bold);
	return object.getLocalBounds().width;
}

void drawText(sf::RenderTarget &target, const AssetCache &assets,
	const std::string &text, unsigned characterSize, float x, float y,
	sf::Color color, Align align, bool bold) {
	if (!assets.hasFont()) {
		return;
	}
	sf::Text object = makeText(assets, text, characterSize, color, bold);
	const sf::FloatRect bounds = object.getLocalBounds();
	float px = x;
	if (align == Align::Center) {
		px = x - bounds.width / 2.0f - bounds.left;
	}
	else if (align == Align::Right) {
		px = x - bounds.width - bounds.left;
	}
	else {
		px = x - bounds.left;
	}
	object.setPosition(std::round(px), std::round(y - bounds.top));
	target.draw(object);
}

void drawTextCentered(sf::RenderTarget &target, const AssetCache &assets,
	const std::string &text, unsigned characterSize, float centerX, float centerY,
	sf::Color color, bool bold) {
	if (!assets.hasFont()) {
		return;
	}
	sf::Text object = makeText(assets, text, characterSize, color, bold);
	const sf::FloatRect bounds = object.getLocalBounds();
	object.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
	object.setPosition(std::round(centerX), std::round(centerY));
	target.draw(object);
}

std::vector<std::string> wrapLines(const AssetCache &assets, const std::string &text,
	unsigned characterSize, float maxWidth, bool bold) {
	std::vector<std::string> lines;
	for (const std::string &paragraph : splitParagraphs(text)) {
		if (paragraph.empty()) {
			lines.push_back("");
			continue;
		}
		std::istringstream words(paragraph);
		std::string word;
		std::string currentLine;
		while (words >> word) {
			const std::string candidate = currentLine.empty() ? word : currentLine + " " + word;
			if (!currentLine.empty()
				&& textWidth(assets, candidate, characterSize, bold) > maxWidth) {
				lines.push_back(currentLine);
				currentLine = word;
			}
			else {
				currentLine = candidate;
			}
		}
		if (!currentLine.empty()) {
			lines.push_back(currentLine);
		}
	}
	return lines;
}

float drawWrappedText(sf::RenderTarget &target, const AssetCache &assets,
	const std::string &text, unsigned characterSize, float x, float y,
	float maxWidth, float lineHeight, sf::Color color, bool bold) {
	if (!assets.hasFont()) {
		return y;
	}
	const std::vector<std::string> lines = wrapLines(assets, text, characterSize, maxWidth, bold);
	float currentY = y;
	for (const std::string &line : lines) {
		if (!line.empty()) {
			drawText(target, assets, line, characterSize, x, currentY, color, Align::Left, bold);
		}
		currentY += lineHeight;
	}
	return currentY;
}

void drawPanel(sf::RenderTarget &target, const sf::FloatRect &rect,
	sf::Color fill, sf::Color outline, float thickness) {
	sf::RectangleShape shape(sf::Vector2f(rect.width, rect.height));
	shape.setPosition(rect.left, rect.top);
	shape.setFillColor(fill);
	shape.setOutlineColor(outline);
	shape.setOutlineThickness(thickness);
	target.draw(shape);
}

void drawButton(sf::RenderTarget &target, const AssetCache &assets,
	const sf::FloatRect &rect, const std::string &label, bool hovered,
	bool selected, bool enabled, bool primary, unsigned fontSize) {
	sf::Color fill(40, 62, 56);
	sf::Color outline(88, 118, 108);
	sf::Color textColor(232, 240, 232);
	if (!enabled) {
		fill = sf::Color(32, 42, 40, 205);
		outline = sf::Color(58, 70, 68);
		textColor = sf::Color(120, 132, 126);
	}
	else if (selected) {
		fill = hovered ? sf::Color(54, 136, 92) : sf::Color(40, 112, 78);
		outline = sf::Color(236, 192, 86);
		textColor = sf::Color(255, 250, 230);
	}
	else if (primary) {
		fill = hovered ? sf::Color(56, 148, 98) : sf::Color(38, 118, 82);
		outline = hovered ? sf::Color(242, 214, 132) : sf::Color(182, 212, 182);
		textColor = sf::Color(255, 252, 240);
	}
	else if (hovered) {
		fill = sf::Color(56, 90, 80);
		outline = sf::Color(206, 228, 214);
	}
	drawPanel(target, rect, fill, outline, selected || primary ? 2.5f : 1.5f);
	drawTextCentered(target, assets, label, fontSize,
		rect.left + rect.width / 2.0f, rect.top + rect.height / 2.0f,
		textColor, selected || primary);
}

}
