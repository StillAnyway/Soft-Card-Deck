#include "SaatAathView.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>

#include "RulesPage.h"
#include "../shared/UI.h"
#include "../../games/saat_aath/Rules.h"

namespace SoftCardDeck {

namespace {

using namespace SoftCardDeck::SaatAath;

constexpr float kViewWidth = 1200.0f;
constexpr float kViewHeight = 850.0f;
constexpr float kTableCardWidth = 70.0f;
constexpr float kTableCardHeight = 100.0f;
constexpr float kTableGap = 18.0f;
constexpr float kBotTableY = 152.0f;
constexpr float kHumanTableY = 478.0f;
constexpr float kHandCardWidth = 78.0f;
constexpr float kHandCardHeight = 111.0f;
constexpr float kHandStep = 86.0f;
constexpr float kHandY = 716.0f;
constexpr float kExchangeCardWidth = 82.0f;
constexpr float kExchangeCardHeight = 116.0f;

const sf::Color kCream(246, 240, 218);
const sf::Color kMuted(176, 198, 184);
const sf::Color kGold(242, 198, 92);
const sf::Color kGreen(124, 230, 154);
const sf::Color kRed(255, 140, 128);

std::string signedNumber(int value) {
	if (value > 0) {
		return "+" + std::to_string(value);
	}
	return std::to_string(value);
}

std::string playerName(PlayerId player) {
	return player == PlayerId::Human ? "YOU" : "BOT";
}

std::string roleName(const PlayerObservation &obs, PlayerId player) {
	return player == obs.dealer ? "Dealer" : "Caller";
}

std::string cardText(const Card &card) {
	return Rules::cardName(card);
}

sf::FloatRect topRulesRect() {
	return sf::FloatRect(972.0f, 9.0f, 96.0f, 36.0f);
}

sf::FloatRect topMenuRect() {
	return sf::FloatRect(1078.0f, 9.0f, 100.0f, 36.0f);
}

sf::FloatRect setupQuickRect() {
	return sf::FloatRect(180.0f, 160.0f, 380.0f, 52.0f);
}

sf::FloatRect setupMatchRect() {
	return sf::FloatRect(620.0f, 160.0f, 400.0f, 52.0f);
}

sf::FloatRect setupEasyRect() {
	return sf::FloatRect(180.0f, 252.0f, 380.0f, 52.0f);
}

sf::FloatRect setupNormalRect() {
	return sf::FloatRect(620.0f, 252.0f, 400.0f, 52.0f);
}

sf::FloatRect setupStandardRect() {
	return sf::FloatRect(180.0f, 344.0f, 560.0f, 52.0f);
}

sf::FloatRect setupOrdinaryRect() {
	return sf::FloatRect(760.0f, 344.0f, 260.0f, 52.0f);
}

sf::FloatRect setupExchangeOnRect() {
	return sf::FloatRect(180.0f, 436.0f, 300.0f, 52.0f);
}

sf::FloatRect setupExchangeOffRect() {
	return sf::FloatRect(500.0f, 436.0f, 300.0f, 52.0f);
}

sf::FloatRect setupStartRect() {
	return sf::FloatRect(390.0f, 726.0f, 260.0f, 56.0f);
}

sf::FloatRect setupBackRect() {
	return sf::FloatRect(680.0f, 726.0f, 160.0f, 56.0f);
}

sf::FloatRect resultPrimaryRect() {
	return sf::FloatRect(338.0f, 704.0f, 340.0f, 56.0f);
}

sf::FloatRect resultMenuRect() {
	return sf::FloatRect(702.0f, 704.0f, 160.0f, 56.0f);
}

sf::FloatRect matchPrimaryRect() {
	return sf::FloatRect(378.0f, 704.0f, 260.0f, 56.0f);
}

sf::FloatRect matchMenuRect() {
	return sf::FloatRect(662.0f, 704.0f, 160.0f, 56.0f);
}

sf::FloatRect tableRect(int stackIndex, bool human) {
	const float totalWidth = 5.0f * kTableCardWidth + 4.0f * kTableGap;
	const float startX = (kViewWidth - totalWidth) / 2.0f;
	return sf::FloatRect(startX + static_cast<float>(stackIndex) * (kTableCardWidth + kTableGap),
		human ? kHumanTableY : kBotTableY, kTableCardWidth, kTableCardHeight);
}

sf::FloatRect handRect(int index, int count) {
	if (count <= 0) {
		return sf::FloatRect(600.0f, kHandY, kHandCardWidth, kHandCardHeight);
	}
	const float totalWidth = kHandCardWidth + static_cast<float>(count - 1) * kHandStep;
	const float startX = (kViewWidth - totalWidth) / 2.0f;
	return sf::FloatRect(startX + static_cast<float>(index) * kHandStep,
		kHandY, kHandCardWidth, kHandCardHeight);
}

sf::FloatRect exchangeBackRect(int slot) {
	const float step = kExchangeCardWidth + 14.0f;
	const float totalWidth = 5.0f * kExchangeCardWidth + 4.0f * 14.0f;
	const float startX = (kViewWidth - totalWidth) / 2.0f;
	return sf::FloatRect(startX + static_cast<float>(slot) * step, 318.0f,
		kExchangeCardWidth, kExchangeCardHeight);
}

sf::FloatRect exchangeCenterRect() {
	return sf::FloatRect((kViewWidth - kExchangeCardWidth) / 2.0f, 318.0f,
		kExchangeCardWidth, kExchangeCardHeight);
}

sf::FloatRect trumpButtonRect(int index) {
	const float width = 170.0f;
	const float gap = 18.0f;
	const float totalWidth = 4.0f * width + 3.0f * gap;
	const float startX = (kViewWidth - totalWidth) / 2.0f;
	return sf::FloatRect(startX + static_cast<float>(index) * (width + gap),
		350.0f, width, 60.0f);
}

void drawFelt(sf::RenderTarget &target) {
	sf::RectangleShape background(sf::Vector2f(kViewWidth, kViewHeight));
	background.setFillColor(sf::Color(16, 58, 43));
	target.draw(background);
	sf::RectangleShape inner(sf::Vector2f(kViewWidth - 48.0f, kViewHeight - 104.0f));
	inner.setPosition(24.0f, 72.0f);
	inner.setFillColor(sf::Color(20, 68, 50));
	inner.setOutlineColor(sf::Color(38, 92, 68));
	inner.setOutlineThickness(1.0f);
	target.draw(inner);
}

void drawFallbackCard(sf::RenderTarget &target, const AssetCache &assets,
	const Card &card, const sf::FloatRect &rect, float alpha) {
	const sf::Uint8 a = static_cast<sf::Uint8>(std::max(0.0f, std::min(255.0f, alpha)));
	sf::RectangleShape shape(sf::Vector2f(rect.width, rect.height));
	shape.setPosition(rect.left, rect.top);
	shape.setFillColor(sf::Color(246, 240, 225, a));
	shape.setOutlineColor(sf::Color(35, 42, 40, a));
	shape.setOutlineThickness(1.5f);
	target.draw(shape);
	const bool red = card.suit == Suit::HEARTS || card.suit == Suit::DIAMONDS;
	const sf::Color ink = red ? sf::Color(170, 36, 36, a) : sf::Color(25, 30, 32, a);
	UI::drawText(target, assets, Rules::rankName(card.rank), 20,
		rect.left + rect.width * 0.5f, rect.top + rect.height * 0.30f, ink, UI::Align::Center, true);
	UI::drawText(target, assets, Rules::suitName(card.suit), 11,
		rect.left + rect.width * 0.5f, rect.top + rect.height * 0.62f, ink, UI::Align::Center, false);
}

void drawCardFace(sf::RenderTarget &target, const AssetCache &assets,
	const Card &card, const sf::FloatRect &rect, bool dim, float extraAlpha = 255.0f) {
	const float alpha = std::min(extraAlpha, dim ? 135.0f : 255.0f);
	const sf::Uint8 a = static_cast<sf::Uint8>(std::max(0.0f, alpha));
	const sf::Texture *texture = assets.cardTexture(card);
	if (texture == nullptr) {
		drawFallbackCard(target, assets, card, rect, alpha);
		return;
	}
	sf::Sprite sprite(*texture);
	const sf::Vector2u size = texture->getSize();
	if (size.x > 0 && size.y > 0) {
		sprite.setScale(rect.width / static_cast<float>(size.x),
			rect.height / static_cast<float>(size.y));
	}
	sprite.setPosition(rect.left, rect.top);
	sprite.setColor(sf::Color(255, 255, 255, a));
	target.draw(sprite);
}

void drawCardBack(sf::RenderTarget &target, const AssetCache &assets,
	const sf::FloatRect &rect, float alpha = 255.0f) {
	const sf::Uint8 a = static_cast<sf::Uint8>(std::max(0.0f, std::min(255.0f, alpha)));
	const sf::Texture *texture = assets.backTexture();
	if (texture == nullptr) {
		sf::RectangleShape shape(sf::Vector2f(rect.width, rect.height));
		shape.setPosition(rect.left, rect.top);
		shape.setFillColor(sf::Color(34, 66, 118, a));
		shape.setOutlineColor(sf::Color(206, 218, 232, a));
		shape.setOutlineThickness(2.0f);
		target.draw(shape);
		UI::drawText(target, assets, "?", 24, rect.left + rect.width / 2.0f,
			rect.top + rect.height / 2.0f - 14.0f, sf::Color(235, 240, 248, a),
			UI::Align::Center, true);
		return;
	}
	sf::Sprite sprite(*texture);
	const sf::Vector2u size = texture->getSize();
	if (size.x > 0 && size.y > 0) {
		sprite.setScale(rect.width / static_cast<float>(size.x),
			rect.height / static_cast<float>(size.y));
	}
	sprite.setPosition(rect.left, rect.top);
	sprite.setColor(sf::Color(255, 255, 255, a));
	target.draw(sprite);
}

void drawBorder(sf::RenderTarget &target, const sf::FloatRect &rect,
	sf::Color color, float thickness, float inflate = 0.0f) {
	sf::RectangleShape shape(sf::Vector2f(rect.width + inflate * 2.0f, rect.height + inflate * 2.0f));
	shape.setPosition(rect.left - inflate, rect.top - inflate);
	shape.setFillColor(sf::Color::Transparent);
	shape.setOutlineColor(color);
	shape.setOutlineThickness(thickness);
	target.draw(shape);
}

void drawBadge(sf::RenderTarget &target, const AssetCache &assets,
	const sf::FloatRect &rect, const std::string &text, sf::Color fill,
	sf::Color textColor, unsigned size = 10) {
	const float width = 34.0f;
	const float height = 18.0f;
	sf::RectangleShape badge(sf::Vector2f(width, height));
	badge.setPosition(rect.left + rect.width - width - 2.0f, rect.top + 3.0f);
	badge.setFillColor(fill);
	badge.setOutlineColor(sf::Color(30, 30, 30, 180));
	badge.setOutlineThickness(1.0f);
	target.draw(badge);
	UI::drawTextCentered(target, assets, text, size,
		badge.getPosition().x + width / 2.0f, badge.getPosition().y + height / 2.0f,
		textColor, true);
}

void drawSpecialBadge(sf::RenderTarget &target, const AssetCache &assets,
	const GameConfig &config, const Card &card, const sf::FloatRect &rect) {
	if (!config.specialSevens || !Rules::isSpecialSeven(card, true)) {
		return;
	}
	sf::RectangleShape strip(sf::Vector2f(rect.width, 17.0f));
	strip.setPosition(rect.left, rect.top + rect.height - 19.0f);
	strip.setFillColor(sf::Color(196, 132, 34, 225));
	target.draw(strip);
	UI::drawTextCentered(target, assets, "TOP TRUMP", 9,
		rect.left + rect.width / 2.0f, rect.top + rect.height - 10.5f,
		sf::Color(255, 250, 228), true);
}

void drawTrumpBadge(sf::RenderTarget &target, const AssetCache &assets,
	const sf::FloatRect &rect, const std::string &label, sf::Color fill,
	sf::Color textColor) {
	drawBadge(target, assets, rect, label, fill, textColor, 10);
}

void drawTopBar(sf::RenderTarget &target, const AssetCache &assets,
	const GameConfig &config, const PlayerObservation &obs, sf::Vector2f mouse) {
	sf::RectangleShape bar(sf::Vector2f(kViewWidth, 54.0f));
	bar.setFillColor(sf::Color(7, 26, 20, 240));
	target.draw(bar);
	sf::RectangleShape line(sf::Vector2f(kViewWidth, 1.5f));
	line.setPosition(0.0f, 53.0f);
	line.setFillColor(sf::Color(150, 132, 72, 180));
	target.draw(line);

	UI::drawText(target, assets, "7-8", 28, 20.0f, 10.0f, kGold, UI::Align::Left, true);
	UI::drawText(target, assets, "Round " + std::to_string(obs.roundNumber)
		+ "/" + std::to_string(obs.totalRounds), 19, 106.0f, 15.0f,
		kCream, UI::Align::Left, true);
	const std::string trumpText = obs.trump.has_value()
		? "Trump: " + Rules::suitName(*obs.trump) : "Trump: not called";
	UI::drawText(target, assets, trumpText, 19, 270.0f, 15.0f, kCream, UI::Align::Left, false);
	std::string trickText;
	if (obs.phase == Phase::ExchangePull || obs.phase == Phase::ExchangeReturn) {
		trickText = "Card exchange";
	}
	else if (obs.phase == Phase::ChooseTrump) {
		trickText = "Calling trump";
	}
	else if (obs.completedTricks < kTrickTotal) {
		trickText = "Trick " + std::to_string(obs.completedTricks + 1) + " of 15";
	}
	else {
		trickText = "Round complete";
	}
	UI::drawText(target, assets, trickText, 19, 520.0f, 15.0f, kCream, UI::Align::Left, false);
	(void)config;

	const bool rulesHovered = UI::contains(topRulesRect(), mouse);
	const bool menuHovered = UI::contains(topMenuRect(), mouse);
	UI::drawButton(target, assets, topRulesRect(), "Rules", rulesHovered, false, true, false, 16);
	UI::drawButton(target, assets, topMenuRect(), "Menu", menuHovered, false, true, false, 16);
}

void drawInfoLines(sf::RenderTarget &target, const AssetCache &assets,
	const PlayerObservation &obs) {
	auto makeLine = [&](PlayerId player) {
		const int index = playerIndex(player);
		std::string line = playerName(player) + "   " + roleName(obs, player)
			+ "  |  Target " + std::to_string(obs.quota[static_cast<std::size_t>(index)])
			+ "  |  Won " + std::to_string(obs.tricksWon[static_cast<std::size_t>(index)])
			+ "  |  Hand " + std::to_string(obs.handCounts[static_cast<std::size_t>(index)]);
		if (obs.mode == GameMode::Match) {
			line += "  |  Match " + signedNumber(obs.matchScore[static_cast<std::size_t>(index)]);
		}
		return line;
	};
	UI::drawText(target, assets, makeLine(PlayerId::Bot), 17, 390.0f, 59.0f,
		sf::Color(226, 236, 224), UI::Align::Center, true);
	UI::drawText(target, assets, makeLine(PlayerId::Human), 17, 600.0f, 586.0f,
		sf::Color(240, 238, 214), UI::Align::Center, true);
}

void drawBotHandBacks(sf::RenderTarget &target, const AssetCache &assets,
	const PlayerObservation &obs) {
	const int count = obs.handCounts[playerIndex(PlayerId::Bot)];
	if (count <= 0) {
		UI::drawText(target, assets, "BOT private hand: 0", 13, 600.0f, 104.0f,
			kMuted, UI::Align::Center, false);
		return;
	}
	const float width = 34.0f;
	const float height = 48.0f;
	const float step = 40.0f;
	const float totalWidth = width + static_cast<float>(count - 1) * step;
	const float startX = (kViewWidth - totalWidth) / 2.0f;
	for (int i = 0; i < count; ++i) {
		const sf::FloatRect rect(startX + static_cast<float>(i) * step, 86.0f, width, height);
		drawCardBack(target, assets, rect, 235.0f);
	}
}

bool moveExists(const std::vector<Move> &moves, CardSource::Kind kind, int stackIndex,
	CardId cardId = -1) {
	for (const Move &move : moves) {
		if (move.source.kind == kind && move.source.stackIndex == stackIndex
			&& (cardId < 0 || move.cardId == cardId)) {
			return true;
		}
	}
	return false;
}

void drawTableRow(sf::RenderTarget &target, const AssetCache &assets,
	const std::array<PublicStack, 5> &stacks, bool human, const GameConfig &config,
	const PlayerObservation &obs, sf::Vector2f mouse, bool playableNow) {
	for (int i = 0; i < kStackCount; ++i) {
		const sf::FloatRect rect = tableRect(i, human);
		const PublicStack &stack = stacks[static_cast<std::size_t>(i)];
		if (stack.top.has_value()) {
			if (stack.hasCovered) {
				sf::FloatRect behind = rect;
				behind.left += 5.0f;
				behind.top += 6.0f;
				drawCardBack(target, assets, behind, 190.0f);
			}
			bool isLegal = false;
			bool dim = false;
			if (human && playableNow) {
				isLegal = moveExists(obs.legalMoves, CardSource::Kind::Table, i, stack.top->id);
				dim = !isLegal;
			}
			drawCardFace(target, assets, *stack.top, rect, dim);
			drawSpecialBadge(target, assets, config, *stack.top, rect);
			if (human && playableNow && isLegal) {
				const bool hovered = UI::contains(rect, mouse);
				drawBorder(target, rect, hovered ? kGold : kGreen, hovered ? 4.0f : 3.0f, 1.0f);
			}
		}
		else if (stack.hasCovered) {
			drawCardBack(target, assets, rect, 145.0f);
			UI::drawTextCentered(target, assets, "hidden", 11,
				rect.left + rect.width / 2.0f, rect.top + rect.height / 2.0f,
				sf::Color(220, 228, 220), false);
			drawBorder(target, rect, sf::Color(220, 184, 92, 140), 2.0f, 0.0f);
		}
		else {
			UI::drawPanel(target, rect, sf::Color(0, 0, 0, 30),
				sf::Color(125, 155, 138, 80), 1.0f);
		}
	}
}

void drawHandRow(sf::RenderTarget &target, const AssetCache &assets,
	const GameConfig &config, const PlayerObservation &obs, sf::Vector2f mouse) {
	const bool playPhase = obs.phase == Phase::AwaitLead || obs.phase == Phase::AwaitFollow;
	const bool playableNow = playPhase && obs.currentActor.has_value()
		&& *obs.currentActor == PlayerId::Human;
	const bool returnPhase = obs.phase == Phase::ExchangeReturn
		&& obs.exchangeWinner.has_value() && *obs.exchangeWinner == PlayerId::Human;
	const CardId pulledId = obs.exchangePulledCard.has_value()
		? obs.exchangePulledCard->id : -1;
	const int count = static_cast<int>(obs.hand.size());
	for (int i = 0; i < count; ++i) {
		const sf::FloatRect rect = handRect(i, count);
		const Card &card = obs.hand[static_cast<std::size_t>(i)];
		const bool hovered = UI::contains(rect, mouse);
		const bool legal = playableNow && moveExists(obs.legalMoves, CardSource::Kind::Hand, -1, card.id);
		const bool dim = playPhase && !legal;
		bool highlight = false;
		sf::Color border = kGreen;
		float thickness = 3.0f;
		if (playableNow && legal) {
			highlight = true;
			if (hovered) {
				border = kGold;
				thickness = 4.0f;
			}
		}
		if (returnPhase) {
			highlight = true;
			if (card.id == pulledId) {
				border = kGold;
				thickness = 3.0f;
			}
			else if (hovered) {
				border = kGold;
				thickness = 4.0f;
			}
			else {
				border = sf::Color(150, 230, 180);
				thickness = 2.5f;
			}
		}
		drawCardFace(target, assets, card, rect, dim);
		drawSpecialBadge(target, assets, config, card, rect);
		if (highlight) {
			drawBorder(target, rect, border, thickness, 1.0f);
		}
		if (returnPhase && card.id == pulledId) {
			drawTrumpBadge(target, assets, rect, "NEW", sf::Color(220, 160, 48),
				sf::Color(30, 26, 16));
		}
	}
}

void drawTrickArea(sf::RenderTarget &target, const AssetCache &assets,
	const GameConfig &config, const PlayerObservation &obs) {
	const sf::FloatRect leadRect(509.0f, 298.0f, 78.0f, 111.0f);
	const sf::FloatRect followRect(613.0f, 298.0f, 78.0f, 111.0f);
	UI::drawTextCentered(target, assets, "Trick "
		+ std::to_string(obs.completedTricks + 1) + " of 15", 18, 600.0f, 272.0f,
		sf::Color(216, 230, 214), true);
	if (obs.currentTrick.lead.has_value()) {
		const TrickCard &lead = *obs.currentTrick.lead;
		drawCardFace(target, assets, lead.card, leadRect, false);
		drawSpecialBadge(target, assets, config, lead.card, leadRect);
		UI::drawTextCentered(target, assets, playerName(lead.player) + " led", 13,
			leadRect.left + leadRect.width / 2.0f, 416.0f, kMuted, false);
	}
	else {
		UI::drawPanel(target, leadRect, sf::Color(0, 0, 0, 28),
			sf::Color(128, 160, 140, 90), 1.0f);
		UI::drawTextCentered(target, assets, "lead", 12,
			leadRect.left + leadRect.width / 2.0f, leadRect.top + leadRect.height / 2.0f,
			sf::Color(140, 172, 154), false);
	}
	if (obs.currentTrick.follow.has_value()) {
		const TrickCard &follow = *obs.currentTrick.follow;
		drawCardFace(target, assets, follow.card, followRect, false);
		drawSpecialBadge(target, assets, config, follow.card, followRect);
		UI::drawTextCentered(target, assets, playerName(follow.player) + " replied", 13,
			followRect.left + followRect.width / 2.0f, 416.0f, kMuted, false);
	}
	else if (obs.currentTrick.lead.has_value()) {
		UI::drawPanel(target, followRect, sf::Color(0, 0, 0, 28),
			sf::Color(128, 160, 140, 90), 1.0f);
		UI::drawTextCentered(target, assets, "reply", 12,
			followRect.left + followRect.width / 2.0f, followRect.top + followRect.height / 2.0f,
			sf::Color(140, 172, 154), false);
	}
	if (obs.phase == Phase::TrickComplete && obs.currentTrick.winner.has_value()) {
		const PlayerId winner = *obs.currentTrick.winner;
		UI::drawTextCentered(target, assets,
			winner == PlayerId::Human ? "YOU win the trick!" : "BOT wins the trick!",
			20, 600.0f, 442.0f, winner == PlayerId::Human ? kGreen : kRed, true);
	}
}

void drawExchangeArea(sf::RenderTarget &target, const AssetCache &assets,
	const GameConfig &config, const PlayerObservation &obs, sf::Vector2f mouse) {
	if (obs.phase == Phase::ExchangePull) {
		const bool humanWinner = obs.exchangeWinner.has_value()
			&& *obs.exchangeWinner == PlayerId::Human;
		UI::drawTextCentered(target, assets,
			humanWinner ? "Choose one of BOT's face-down cards to pull"
				: "BOT is pulling a blind card from your hand",
			20, 600.0f, 286.0f, kCream, true);
		for (int slot = 0; slot < 5; ++slot) {
			const sf::FloatRect rect = exchangeBackRect(slot);
			drawCardBack(target, assets, rect, humanWinner ? 255.0f : 190.0f);
			if (humanWinner) {
				const bool hovered = UI::contains(rect, mouse);
				drawBorder(target, rect, hovered ? kGold : sf::Color(130, 206, 166),
					hovered ? 4.0f : 2.5f, 1.0f);
			}
		}
		UI::drawTextCentered(target, assets,
			"No card identities are shown before the pull.", 15, 600.0f, 454.0f,
			kMuted, false);
		return;
	}
	if (obs.phase == Phase::ExchangeReturn) {
		const bool humanWinner = obs.exchangeWinner.has_value()
			&& *obs.exchangeWinner == PlayerId::Human;
		if (obs.exchangePulledCard.has_value()) {
			const sf::FloatRect rect = exchangeCenterRect();
			drawCardFace(target, assets, *obs.exchangePulledCard, rect, false);
			drawSpecialBadge(target, assets, config, *obs.exchangePulledCard, rect);
			drawBorder(target, rect, kGold, 3.0f, 1.0f);
			drawTrumpBadge(target, assets, rect, humanWinner ? "NEW" : "TAKEN",
				humanWinner ? sf::Color(220, 160, 48) : sf::Color(168, 92, 76),
				sf::Color(30, 24, 20));
			UI::drawTextCentered(target, assets,
				humanWinner ? "Newly drawn card - cannot be returned"
					: "BOT took this card from your hand",
				19, 600.0f, 286.0f, kCream, true);
			UI::drawTextCentered(target, assets,
				humanWinner ? "Return one of your other five cards."
					: "BOT is choosing a card to return...",
				16, 600.0f, 454.0f, kMuted, false);
		}
	}
}

void drawTrumpChoice(sf::RenderTarget &target, const AssetCache &assets,
	const PlayerObservation &obs, sf::Vector2f mouse) {
	if (obs.caller == PlayerId::Human) {
		UI::drawTextCentered(target, assets,
			"Choose trump using only your five private cards", 22, 600.0f, 304.0f,
			kCream, true);
		for (int i = 0; i < 4; ++i) {
			const Suit suit = Rules::allSuits()[static_cast<std::size_t>(i)];
			const sf::FloatRect rect = trumpButtonRect(i);
			const bool hovered = UI::contains(rect, mouse);
			UI::drawButton(target, assets, rect, Rules::suitName(suit), hovered,
				false, true, hovered, 21);
		}
		UI::drawTextCentered(target, assets, "The table is dealt after the call. The dealer never chooses.",
			15, 600.0f, 434.0f, kMuted, false);
	}
	else {
		UI::drawTextCentered(target, assets, "BOT is choosing trump...", 25, 600.0f, 372.0f,
			kCream, true);
		UI::drawTextCentered(target, assets, "BOT's private hand stays hidden.", 16,
			600.0f, 412.0f, kMuted, false);
	}
}

std::string promptFor(const PlayerObservation &obs) {
	switch (obs.phase) {
		case Phase::ChooseTrump:
			return obs.caller == PlayerId::Human
				? "Choose trump: click Hearts, Spades, Clubs, or Diamonds."
				: "BOT is choosing trump using only its private hand...";
		case Phase::ExchangePull: {
			const bool humanWinner = obs.exchangeWinner.has_value()
				&& *obs.exchangeWinner == PlayerId::Human;
			const std::string count = " (" + std::to_string(obs.exchangeRemaining) + " left)";
			return humanWinner
				? "Exchange" + count + ": pull one face-down card from BOT's hand."
				: "Exchange" + count + ": BOT is pulling a blind card from your hand...";
		}
		case Phase::ExchangeReturn: {
			const bool humanWinner = obs.exchangeWinner.has_value()
				&& *obs.exchangeWinner == PlayerId::Human;
			if (humanWinner) {
				return "Exchange (" + std::to_string(obs.exchangeRemaining)
					+ " left): return a card. The NEW card cannot be returned.";
			}
			return "BOT is returning one of its other cards...";
		}
		case Phase::AwaitLead:
			return obs.currentActor.has_value() && *obs.currentActor == PlayerId::Human
				? "Your turn: lead any available highlighted card."
				: "BOT is thinking...";
		case Phase::AwaitFollow: {
			if (obs.currentActor.has_value() && *obs.currentActor == PlayerId::Human
				&& obs.currentTrick.lead.has_value() && obs.trump.has_value()) {
				const Card &lead = obs.currentTrick.lead->card;
				const Suit suit = Rules::effectiveSuit(lead, *obs.trump, obs.specialSevens);
				return "Follow " + Rules::suitName(suit) + " if you can. (BOT led "
					+ cardText(lead) + ".)";
			}
			return "BOT is thinking...";
		}
		case Phase::TrickComplete:
			return obs.currentTrick.winner.has_value()
				? (*obs.currentTrick.winner == PlayerId::Human
					? "Trick complete - YOU win it. Revealing covered cards..."
					: "Trick complete - BOT wins it. Revealing covered cards...")
				: "Trick complete.";
		default:
			return "";
	}
}

void drawPromptLines(sf::RenderTarget &target, const AssetCache &assets,
	const PlayerObservation &obs, const std::string &toast) {
	const std::string prompt = promptFor(obs);
	if (!prompt.empty()) {
		UI::drawTextCentered(target, assets, prompt, 20, 600.0f, 628.0f, kCream, true);
	}
	if (!toast.empty()) {
		UI::drawTextCentered(target, assets, toast, 17, 600.0f, 655.0f,
			sf::Color(255, 156, 136), false);
	}
	if (!obs.exchangeLog.empty()) {
		const ExchangeRecord &record = obs.exchangeLog.back();
		UI::drawTextCentered(target, assets,
			"Exchange: " + cardText(record.taken) + " taken, "
				+ cardText(record.returned) + " returned", 15, 600.0f, 677.0f,
			kMuted, false);
	}
}

}

SaatAathView::SaatAathView(AssetCache &assets)
	: assets_(assets), bot_() {}

void SaatAathView::openSetup() {
	subScreen_ = SubScreen::Setup;
	showRules_ = false;
	requestMenu_ = false;
	resetPending();
	toast_.clear();
	toastTimer_ = 0.0f;
}

bool SaatAathView::consumeRequestMenu() {
	const bool requested = requestMenu_;
	requestMenu_ = false;
	return requested;
}

void SaatAathView::resetPending() {
	pending_ = PendingAction::None;
	pendingPhase_ = Phase::Idle;
	pendingTimer_ = 0.0f;
}

void SaatAathView::setToast(const std::string &message) {
	toast_ = message;
	toastTimer_ = 3.0f;
}

void SaatAathView::startNewGame() {
	Result result = game_.startGame(setupConfig_);
	if (!result.ok) {
		setToast(result.error);
		return;
	}
	subScreen_ = SubScreen::Playing;
	resetPending();
	showRules_ = false;
	toast_.clear();
	toastTimer_ = 0.0f;
}

void SaatAathView::startNextRoundOrAcknowledge() {
	if (game_.phase() == Phase::RoundOver
		&& game_.config().mode == GameMode::Match
		&& game_.roundNumber() >= game_.totalRounds()) {
		Result result = game_.acknowledgeRound();
		if (!result.ok) {
			setToast(result.error);
			return;
		}
		subScreen_ = SubScreen::MatchResult;
		resetPending();
		return;
	}
	Result result = game_.startNextRound();
	if (!result.ok) {
		setToast(result.error);
		return;
	}
	subScreen_ = SubScreen::Playing;
	resetPending();
	toast_.clear();
	toastTimer_ = 0.0f;
}

void SaatAathView::handleEvent(const sf::Event &event, sf::Vector2f mouse) {
	if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
		if (showRules_) {
			showRules_ = false;
		}
		else if (subScreen_ == SubScreen::Setup) {
			requestMenu_ = true;
		}
		resetPending();
		return;
	}
	if (event.type != sf::Event::MouseButtonPressed
		|| event.mouseButton.button != sf::Mouse::Left) {
		return;
	}
	if (showRules_) {
		if (SaatAathUI::isRulesBackButton(mouse)) {
			showRules_ = false;
		}
		return;
	}
	if (subScreen_ == SubScreen::Setup) {
		handleSetupClick(mouse);
	}
	else if (subScreen_ == SubScreen::Playing) {
		if (UI::contains(topMenuRect(), mouse)) {
			requestMenu_ = true;
			resetPending();
			return;
		}
		if (UI::contains(topRulesRect(), mouse)) {
			showRules_ = true;
			return;
		}
		PlayerObservation obs = game_.observationFor(PlayerId::Human);
		handlePlayingClick(mouse, obs);
	}
	else {
		handleResultClick(mouse);
	}
}

void SaatAathView::handleSetupClick(sf::Vector2f mouse) {
	if (UI::contains(setupBackRect(), mouse)) {
		requestMenu_ = true;
		return;
	}
	if (UI::contains(setupStartRect(), mouse)) {
		startNewGame();
		return;
	}
	if (UI::contains(setupQuickRect(), mouse)) {
		setupConfig_.mode = GameMode::QuickGame;
		return;
	}
	if (UI::contains(setupMatchRect(), mouse)) {
		setupConfig_.mode = GameMode::Match;
		return;
	}
	if (UI::contains(setupEasyRect(), mouse)) {
		setupConfig_.difficulty = Difficulty::Easy;
		return;
	}
	if (UI::contains(setupNormalRect(), mouse)) {
		setupConfig_.difficulty = Difficulty::Normal;
		return;
	}
	if (UI::contains(setupStandardRect(), mouse)) {
		setupConfig_.specialSevens = true;
		return;
	}
	if (UI::contains(setupOrdinaryRect(), mouse)) {
		setupConfig_.specialSevens = false;
		return;
	}
	if (setupConfig_.mode == GameMode::Match) {
		if (UI::contains(setupExchangeOnRect(), mouse)) {
			setupConfig_.exchangeEnabled = true;
			return;
		}
		if (UI::contains(setupExchangeOffRect(), mouse)) {
			setupConfig_.exchangeEnabled = false;
			return;
		}
	}
}

void SaatAathView::handlePlayingClick(sf::Vector2f mouse, const PlayerObservation &obs) {
	if (obs.phase == Phase::ChooseTrump && obs.caller == PlayerId::Human) {
		for (int i = 0; i < 4; ++i) {
			if (UI::contains(trumpButtonRect(i), mouse)) {
				Result result = game_.chooseTrump(PlayerId::Human, Rules::allSuits()[static_cast<std::size_t>(i)]);
				if (!result.ok) {
					setToast(result.error);
				}
				else {
					toast_.clear();
					toastTimer_ = 0.0f;
				}
				return;
			}
		}
		return;
	}

	if (obs.phase == Phase::ExchangePull && obs.exchangeWinner.has_value()
		&& *obs.exchangeWinner == PlayerId::Human) {
		for (int slot = 0; slot < 5; ++slot) {
			if (UI::contains(exchangeBackRect(slot), mouse)) {
				Result result = game_.pullCard(PlayerId::Human, slot);
				if (!result.ok) {
					setToast(result.error);
				}
				else {
					toast_.clear();
					toastTimer_ = 0.0f;
				}
				return;
			}
		}
		return;
	}

	if (obs.phase == Phase::ExchangeReturn && obs.exchangeWinner.has_value()
		&& *obs.exchangeWinner == PlayerId::Human) {
		const int count = static_cast<int>(obs.hand.size());
		for (int i = 0; i < count; ++i) {
			if (!UI::contains(handRect(i, count), mouse)) {
				continue;
			}
			const Card &card = obs.hand[static_cast<std::size_t>(i)];
			if (obs.exchangePulledCard.has_value() && card.id == obs.exchangePulledCard->id) {
				setToast("The newly drawn card cannot be returned.");
				return;
			}
			Result result = game_.returnCard(PlayerId::Human, card.id);
			if (!result.ok) {
				setToast(result.error);
			}
			else {
				toast_.clear();
				toastTimer_ = 0.0f;
			}
			return;
		}
		return;
	}

	if ((obs.phase == Phase::AwaitLead || obs.phase == Phase::AwaitFollow)
		&& obs.currentActor.has_value() && *obs.currentActor == PlayerId::Human) {
		const int count = static_cast<int>(obs.hand.size());
		for (int i = 0; i < count; ++i) {
			if (!UI::contains(handRect(i, count), mouse)) {
				continue;
			}
			Move move{ PlayerId::Human, obs.hand[static_cast<std::size_t>(i)].id,
				CardSource{ CardSource::Kind::Hand, -1 } };
			Result result = game_.play(PlayerId::Human, move);
			if (!result.ok) {
				setToast(result.error);
			}
			else {
				toast_.clear();
				toastTimer_ = 0.0f;
			}
			return;
		}
		for (int stack = 0; stack < kStackCount; ++stack) {
			if (!UI::contains(tableRect(stack, true), mouse)) {
				continue;
			}
			if (obs.ownTable[static_cast<std::size_t>(stack)].top.has_value()) {
				Move move{ PlayerId::Human,
					obs.ownTable[static_cast<std::size_t>(stack)].top->id,
					CardSource{ CardSource::Kind::Table, stack } };
				Result result = game_.play(PlayerId::Human, move);
				if (!result.ok) {
					setToast(result.error);
				}
				else {
					toast_.clear();
					toastTimer_ = 0.0f;
				}
			}
			else if (obs.ownTable[static_cast<std::size_t>(stack)].hasCovered) {
				setToast("That covered card is not playable yet.");
			}
			return;
		}
	}
}

void SaatAathView::handleResultClick(sf::Vector2f mouse) {
	if (subScreen_ == SubScreen::RoundResult) {
		if (UI::contains(resultMenuRect(), mouse)) {
			requestMenu_ = true;
			resetPending();
			return;
		}
		if (UI::contains(resultPrimaryRect(), mouse)) {
			startNextRoundOrAcknowledge();
		}
		return;
	}
	if (subScreen_ == SubScreen::MatchResult) {
		if (UI::contains(matchMenuRect(), mouse)) {
			requestMenu_ = true;
			resetPending();
			return;
		}
		if (UI::contains(matchPrimaryRect(), mouse)) {
			Result result = game_.restartGame();
			if (!result.ok) {
				setToast(result.error);
				return;
			}
			subScreen_ = SubScreen::Playing;
			resetPending();
			showRules_ = false;
			toast_.clear();
			toastTimer_ = 0.0f;
		}
	}
}

SaatAathView::PendingAction SaatAathView::requiredPending(
	const PlayerObservation &obs) const {
	switch (obs.phase) {
		case Phase::ChooseTrump:
			return obs.caller == PlayerId::Bot
				? PendingAction::ChooseTrump : PendingAction::None;
		case Phase::ExchangePull:
			return obs.exchangeWinner.has_value() && *obs.exchangeWinner == PlayerId::Bot
				? PendingAction::ExchangePull : PendingAction::None;
		case Phase::ExchangeReturn:
			return obs.exchangeWinner.has_value() && *obs.exchangeWinner == PlayerId::Bot
				? PendingAction::ExchangeReturn : PendingAction::None;
		case Phase::AwaitLead:
		case Phase::AwaitFollow:
			return obs.currentActor.has_value() && *obs.currentActor == PlayerId::Bot
				? PendingAction::Play : PendingAction::None;
		case Phase::TrickComplete:
			return PendingAction::AdvanceTrick;
		default:
			return PendingAction::None;
	}
}

float SaatAathView::pendingDelay(PendingAction action,
	const PlayerObservation &obs) const {
	switch (action) {
		case PendingAction::ChooseTrump:
			return obs.exchangeLog.empty() ? 0.50f : 0.95f;
		case PendingAction::ExchangePull:
			return 0.65f;
		case PendingAction::ExchangeReturn:
			return 0.95f;
		case PendingAction::Play:
			return 0.48f;
		case PendingAction::AdvanceTrick:
			return 0.90f;
		default:
			return 0.0f;
	}
}

void SaatAathView::executePending() {
	const PendingAction action = pending_;
	const Phase expectedPhase = pendingPhase_;
	resetPending();
	if (game_.phase() != expectedPhase) {
		return;
	}
	PlayerObservation obs = game_.observationFor(PlayerId::Bot);
	Result result = Result::failure("Bot action could not start.");

	switch (action) {
		case PendingAction::ChooseTrump: {
			if (obs.caller == PlayerId::Bot) {
				const Suit suit = bot_.chooseTrump(obs);
				result = game_.chooseTrump(PlayerId::Bot, suit);
				if (!result.ok) {
					for (Suit fallback : Rules::allSuits()) {
						result = game_.chooseTrump(PlayerId::Bot, fallback);
						if (result.ok) {
							break;
						}
					}
				}
			}
			break;
		}
		case PendingAction::ExchangePull: {
			if (obs.exchangeWinner.has_value() && *obs.exchangeWinner == PlayerId::Bot) {
				const int slot = bot_.chooseExchangePullSlot(obs);
				result = game_.pullCard(PlayerId::Bot, slot);
				if (!result.ok) {
					for (int fallback = 0; fallback < 5; ++fallback) {
						result = game_.pullCard(PlayerId::Bot, fallback);
						if (result.ok) {
							break;
						}
					}
				}
			}
			break;
		}
		case PendingAction::ExchangeReturn: {
			if (obs.exchangeWinner.has_value() && *obs.exchangeWinner == PlayerId::Bot) {
				const CardId chosen = bot_.chooseExchangeReturn(obs);
				result = game_.returnCard(PlayerId::Bot, chosen);
				if (!result.ok) {
					const CardId forbidden = obs.exchangePulledCard.has_value()
						? obs.exchangePulledCard->id : -1;
					for (const Card &card : obs.hand) {
						if (card.id == forbidden) {
							continue;
						}
						result = game_.returnCard(PlayerId::Bot, card.id);
						if (result.ok) {
							break;
						}
					}
				}
			}
			break;
		}
		case PendingAction::Play: {
			if (obs.currentActor.has_value() && *obs.currentActor == PlayerId::Bot
				&& !obs.legalMoves.empty()) {
				const Move chosen = bot_.chooseMove(obs);
				result = game_.play(PlayerId::Bot, chosen);
				if (!result.ok) {
					for (const Move &move : obs.legalMoves) {
						result = game_.play(PlayerId::Bot, move);
						if (result.ok) {
							break;
						}
					}
				}
			}
			break;
		}
		case PendingAction::AdvanceTrick:
			result = game_.advanceAfterTrick();
			break;
		default:
			break;
	}

	if (!result.ok) {
		setToast("Bot action failed: " + result.error);
	}
	syncSubScreen();
}

void SaatAathView::syncSubScreen() {
	if (subScreen_ != SubScreen::Playing) {
		return;
	}
	if (game_.phase() == Phase::RoundOver) {
		subScreen_ = SubScreen::RoundResult;
		resetPending();
	}
	else if (game_.phase() == Phase::MatchOver) {
		subScreen_ = SubScreen::MatchResult;
		resetPending();
	}
}

void SaatAathView::update(float deltaSeconds) {
	if (toastTimer_ > 0.0f) {
		toastTimer_ -= deltaSeconds;
		if (toastTimer_ <= 0.0f) {
			toast_.clear();
		}
	}
	if (showRules_ || subScreen_ != SubScreen::Playing) {
		return;
	}
	syncSubScreen();
	if (subScreen_ != SubScreen::Playing) {
		return;
	}
	const PlayerObservation obs = game_.observationFor(PlayerId::Human);
	const PendingAction needed = requiredPending(obs);
	if (needed == PendingAction::None) {
		resetPending();
		return;
	}
	if (pending_ == PendingAction::None || pending_ != needed || pendingPhase_ != obs.phase) {
		pending_ = needed;
		pendingPhase_ = obs.phase;
		pendingTimer_ = pendingDelay(needed, obs);
		return;
	}
	pendingTimer_ -= deltaSeconds;
	if (pendingTimer_ > 0.0f) {
		return;
	}
	executePending();
}

void SaatAathView::render(sf::RenderTarget &target, sf::Vector2f mouse) {
	if (showRules_) {
		SaatAathUI::drawRulesPage(target, assets_, &game_.config(), mouse);
		return;
	}
	switch (subScreen_) {
		case SubScreen::Setup:
			renderSetup(target, mouse);
			break;
		case SubScreen::Playing:
			renderPlaying(target, mouse);
			break;
		case SubScreen::RoundResult:
			renderRoundResult(target, mouse);
			break;
		case SubScreen::MatchResult:
			renderMatchResult(target, mouse);
			break;
	}
}

void SaatAathView::renderSetup(sf::RenderTarget &target, sf::Vector2f mouse) {
	drawFelt(target);
	UI::drawTextCentered(target, assets_, "SAAT AATH (7-8)", 38, 600.0f, 50.0f,
		sf::Color(250, 238, 202), true);
	UI::drawTextCentered(target, assets_,
		"Human vs local bot  |  15 tricks per round  |  fully offline", 18, 600.0f, 90.0f,
		kMuted, false);
	UI::drawPanel(target, sf::FloatRect(150.0f, 118.0f, 900.0f, 550.0f),
		sf::Color(8, 32, 25, 225), sf::Color(112, 132, 94, 150), 1.5f);

	UI::drawText(target, assets_, "Game mode", 20, 180.0f, 133.0f, kCream, UI::Align::Left, true);
	UI::drawButton(target, assets_, setupQuickRect(), "Quick Game (one round)",
		UI::contains(setupQuickRect(), mouse), setupConfig_.mode == GameMode::QuickGame);
	UI::drawButton(target, assets_, setupMatchRect(), "Match (four rounds)",
		UI::contains(setupMatchRect(), mouse), setupConfig_.mode == GameMode::Match);

	UI::drawText(target, assets_, "Bot difficulty", 20, 180.0f, 225.0f, kCream, UI::Align::Left, true);
	UI::drawButton(target, assets_, setupEasyRect(), "Easy (random legal)",
		UI::contains(setupEasyRect(), mouse), setupConfig_.difficulty == Difficulty::Easy);
	UI::drawButton(target, assets_, setupNormalRect(), "Normal (strategic)",
		UI::contains(setupNormalRect(), mouse), setupConfig_.difficulty == Difficulty::Normal);

	UI::drawText(target, assets_, "Seven variant", 20, 180.0f, 317.0f, kCream, UI::Align::Left, true);
	UI::drawButton(target, assets_, setupStandardRect(), "Standard: 7H & 7S top trumps",
		UI::contains(setupStandardRect(), mouse), setupConfig_.specialSevens);
	UI::drawButton(target, assets_, setupOrdinaryRect(), "Ordinary sevens",
		UI::contains(setupOrdinaryRect(), mouse), !setupConfig_.specialSevens);

	UI::drawText(target, assets_, "Match exchange", 20, 180.0f, 409.0f, kCream, UI::Align::Left, true);
	const bool exchangeAvailable = setupConfig_.mode == GameMode::Match;
	UI::drawButton(target, assets_, setupExchangeOnRect(), "Enabled",
		exchangeAvailable && UI::contains(setupExchangeOnRect(), mouse),
		exchangeAvailable && setupConfig_.exchangeEnabled, exchangeAvailable);
	UI::drawButton(target, assets_, setupExchangeOffRect(), "Disabled",
		exchangeAvailable && UI::contains(setupExchangeOffRect(), mouse),
		exchangeAvailable && !setupConfig_.exchangeEnabled, exchangeAvailable);
	const std::string exchangeNote = exchangeAvailable
		? (setupConfig_.exchangeEnabled
			? "Previous round winner pulls blind cards for each positive delta point."
			: "No cards are pulled between rounds.")
		: "Exchange is only used in four-round Match.";
	UI::drawTextCentered(target, assets_, exchangeNote, 15, 600.0f, 510.0f, kMuted, false);

	std::string summary;
	if (setupConfig_.mode == GameMode::QuickGame) {
		summary = "Quick Game: one 15-trick round against the local bot. Play Again swaps roles, "
			"with no exchange carryover and no cumulative match score.";
	}
	else {
		summary = "Match: four rounds with alternating dealer roles, cumulative signed score, and "
			+ std::string(setupConfig_.exchangeEnabled ? "card exchange enabled." : "card exchange disabled.");
	}
	summary += setupConfig_.specialSevens
		? " Standard sevens: 7H is highest trump, then 7S."
		: " Ordinary sevens: both sevens stay in their printed suits.";
	UI::drawWrappedText(target, assets_, summary, 17, 205.0f, 552.0f, 790.0f, 24.0f,
		sf::Color(224, 234, 222), false);

	UI::drawButton(target, assets_, setupStartRect(), "Start Game",
		UI::contains(setupStartRect(), mouse), false, true, true, 22);
	UI::drawButton(target, assets_, setupBackRect(), "Back",
		UI::contains(setupBackRect(), mouse), false, true, false, 20);
}

void SaatAathView::renderPlaying(sf::RenderTarget &target, sf::Vector2f mouse) {
	drawFelt(target);
	const PlayerObservation obs = game_.observationFor(PlayerId::Human);
	drawTopBar(target, assets_, game_.config(), obs, mouse);
	drawInfoLines(target, assets_, obs);

	const bool playPhase = obs.phase == Phase::AwaitLead || obs.phase == Phase::AwaitFollow;
	const bool playableNow = playPhase && obs.currentActor.has_value()
		&& *obs.currentActor == PlayerId::Human;
	const bool showTables = playPhase || obs.phase == Phase::TrickComplete;

	if (showTables) {
		drawBotHandBacks(target, assets_, obs);
		drawTableRow(target, assets_, obs.opponentTable, false, game_.config(), obs, mouse, false);
		drawTableRow(target, assets_, obs.ownTable, true, game_.config(), obs, mouse, playableNow);
		drawTrickArea(target, assets_, game_.config(), obs);
	}
	else if (obs.phase == Phase::ChooseTrump) {
		drawBotHandBacks(target, assets_, obs);
		drawTrumpChoice(target, assets_, obs, mouse);
	}
	else if (obs.phase == Phase::ExchangePull || obs.phase == Phase::ExchangeReturn) {
		drawExchangeArea(target, assets_, game_.config(), obs, mouse);
	}

	drawHandRow(target, assets_, game_.config(), obs, mouse);
	drawPromptLines(target, assets_, obs, toast_);
}

void SaatAathView::renderRoundResult(sf::RenderTarget &target, sf::Vector2f mouse) {
	drawFelt(target);
	const std::optional<RoundResult> round = game_.roundResult();
	if (!round.has_value()) {
		return;
	}
	const PlayerObservation obs = game_.observationFor(PlayerId::Human);
	const bool isMatch = game_.config().mode == GameMode::Match;
	const std::string title = "Round " + std::to_string(round->roundNumber)
		+ (isMatch ? " of " + std::to_string(game_.totalRounds()) : "") + " Result";
	UI::drawTextCentered(target, assets_, title, 34, 600.0f, 48.0f, kCream, true);

	std::string outcome;
	sf::Color outcomeColor = kGold;
	if (round->draw) {
		outcome = "Round drawn";
		outcomeColor = sf::Color(242, 212, 130);
	}
	else if (round->winner.has_value() && *round->winner == PlayerId::Human) {
		outcome = "You win the round!";
		outcomeColor = kGreen;
	}
	else {
		outcome = "Bot wins the round";
		outcomeColor = kRed;
	}
	UI::drawTextCentered(target, assets_, outcome, 30, 600.0f, 104.0f, outcomeColor, true);

	UI::drawPanel(target, sf::FloatRect(220.0f, 156.0f, 760.0f, 300.0f),
		sf::Color(8, 32, 25, 230), sf::Color(150, 132, 72, 170), 1.5f);
	UI::drawTextCentered(target, assets_, "Player", 17, 285.0f, 180.0f, kMuted, true);
	UI::drawTextCentered(target, assets_, "Role", 17, 465.0f, 180.0f, kMuted, true);
	UI::drawTextCentered(target, assets_, "Tricks", 17, 600.0f, 180.0f, kMuted, true);
	UI::drawTextCentered(target, assets_, "Target", 17, 700.0f, 180.0f, kMuted, true);
	UI::drawTextCentered(target, assets_, "Delta", 17, 820.0f, 180.0f, kMuted, true);
	sf::RectangleShape headerLine(sf::Vector2f(680.0f, 1.0f));
	headerLine.setPosition(260.0f, 200.0f);
	headerLine.setFillColor(sf::Color(104, 128, 108, 150));
	target.draw(headerLine);

	auto drawRow = [&](PlayerId player, float y) {
		const int p = playerIndex(player);
		const int delta = round->delta[static_cast<std::size_t>(p)];
		const sf::Color deltaColor = delta > 0 ? kGreen : (delta < 0 ? kRed : kMuted);
		UI::drawTextCentered(target, assets_, playerName(player), 22, 285.0f, y,
			player == PlayerId::Human ? kCream : sf::Color(226, 220, 204), true);
		UI::drawTextCentered(target, assets_, roleName(obs, player), 20, 465.0f, y, kCream, false);
		UI::drawTextCentered(target, assets_,
			std::to_string(round->tricks[static_cast<std::size_t>(p)]), 22, 600.0f, y,
			kCream, true);
		UI::drawTextCentered(target, assets_,
			std::to_string(round->quota[static_cast<std::size_t>(p)]), 21, 700.0f, y,
			kCream, false);
		UI::drawTextCentered(target, assets_, signedNumber(delta), 22, 820.0f, y,
			deltaColor, true);
	};
	drawRow(PlayerId::Human, 236.0f);
	drawRow(PlayerId::Bot, 288.0f);
	sf::RectangleShape footLine(sf::Vector2f(680.0f, 1.0f));
	footLine.setPosition(260.0f, 322.0f);
	footLine.setFillColor(sf::Color(104, 128, 108, 150));
	target.draw(footLine);

	const std::string totalLine = isMatch
		? "Match total:   YOU " + signedNumber(obs.matchScore[0])
			+ "   |   BOT " + signedNumber(obs.matchScore[1])
		: "Quick Game - single round";
	UI::drawTextCentered(target, assets_, totalLine, 22, 600.0f, 356.0f, kCream, true);

	std::string exchangeLine;
	if (!isMatch) {
		exchangeLine = "Play Again starts a fresh round with swapped roles; no exchange carryover.";
	}
	else if (game_.roundNumber() >= game_.totalRounds()) {
		exchangeLine = "Final round complete. No exchange carryover.";
	}
	else if (!game_.config().exchangeEnabled) {
		exchangeLine = "Card exchange is disabled for this match.";
	}
	else if (round->winner.has_value()
		&& round->delta[playerIndex(*round->winner)] > 0) {
		const int exchanges = round->delta[playerIndex(*round->winner)];
		exchangeLine = std::string(*round->winner == PlayerId::Human ? "You" : "BOT")
			+ " earned " + std::to_string(exchanges) + " exchange"
			+ (exchanges == 1 ? "" : "s") + " next round.";
	}
	else {
		exchangeLine = "Round drawn - no exchange next round.";
	}
	UI::drawTextCentered(target, assets_, exchangeLine, 18, 600.0f, 416.0f, kMuted, false);

	std::string primaryLabel = "Play Again";
	if (isMatch) {
		primaryLabel = game_.roundNumber() >= game_.totalRounds()
			? "View Match Result" : "Next Round";
	}
	UI::drawButton(target, assets_, resultPrimaryRect(), primaryLabel,
		UI::contains(resultPrimaryRect(), mouse), false, true, true, 23);
	UI::drawButton(target, assets_, resultMenuRect(), "Menu",
		UI::contains(resultMenuRect(), mouse), false, true, false, 20);
}

void SaatAathView::renderMatchResult(sf::RenderTarget &target, sf::Vector2f mouse) {
	drawFelt(target);
	const MatchResult result = game_.matchResult();
	UI::drawTextCentered(target, assets_, "Match Result", 36, 600.0f, 46.0f, kCream, true);

	std::string outcome;
	sf::Color outcomeColor = kGold;
	if (result.draw) {
		outcome = "Match drawn";
	}
	else if (result.winner.has_value() && *result.winner == PlayerId::Human) {
		outcome = "You win the match!";
		outcomeColor = kGreen;
	}
	else {
		outcome = "Bot wins the match";
		outcomeColor = kRed;
	}
	UI::drawTextCentered(target, assets_, outcome, 30, 600.0f, 98.0f, outcomeColor, true);
	UI::drawTextCentered(target, assets_,
		"YOU " + signedNumber(result.score[0]) + "     |     BOT "
			+ signedNumber(result.score[1]), 28, 600.0f, 148.0f, sf::Color(250, 238, 202), true);

	UI::drawPanel(target, sf::FloatRect(105.0f, 186.0f, 990.0f, 366.0f),
		sf::Color(8, 32, 25, 230), sf::Color(150, 132, 72, 170), 1.5f);
	const std::array<float, 7> columns = { 165.0f, 280.0f, 405.0f, 545.0f, 690.0f, 835.0f, 985.0f };
	const char *headers[7] = { "Round", "Dealer", "Caller", "Tricks", "YOU delta", "BOT delta", "Outcome" };
	for (int c = 0; c < 7; ++c) {
		UI::drawTextCentered(target, assets_, headers[c], 16,
			columns[static_cast<std::size_t>(c)], 210.0f, kMuted, true);
	}
	sf::RectangleShape headerLine(sf::Vector2f(910.0f, 1.0f));
	headerLine.setPosition(145.0f, 230.0f);
	headerLine.setFillColor(sf::Color(104, 128, 108, 150));
	target.draw(headerLine);

	for (std::size_t i = 0; i < result.rounds.size(); ++i) {
		const RoundResult &round = result.rounds[i];
		const float y = 264.0f + static_cast<float>(i) * 54.0f;
		const int humanDelta = round.delta[playerIndex(PlayerId::Human)];
		const int botDelta = round.delta[playerIndex(PlayerId::Bot)];
		const std::string outcomeText = round.draw ? "Draw"
			: (*round.winner == PlayerId::Human ? "You" : "Bot");
		UI::drawTextCentered(target, assets_, std::to_string(round.roundNumber), 19, columns[0], y, kCream, false);
		UI::drawTextCentered(target, assets_, playerName(round.dealer), 19, columns[1], y, kCream, false);
		UI::drawTextCentered(target, assets_, playerName(round.caller), 19, columns[2], y, kCream, false);
		UI::drawTextCentered(target, assets_,
			std::to_string(round.tricks[0]) + "-" + std::to_string(round.tricks[1]), 19,
			columns[3], y, kCream, true);
		UI::drawTextCentered(target, assets_, signedNumber(humanDelta), 19, columns[4], y,
			humanDelta > 0 ? kGreen : (humanDelta < 0 ? kRed : kMuted), true);
		UI::drawTextCentered(target, assets_, signedNumber(botDelta), 19, columns[5], y,
			botDelta > 0 ? kGreen : (botDelta < 0 ? kRed : kMuted), true);
		UI::drawTextCentered(target, assets_, outcomeText, 19, columns[6], y,
			round.draw ? kGold : (*round.winner == PlayerId::Human ? kGreen : kRed), true);
		if (i + 1 < result.rounds.size()) {
			sf::RectangleShape rowLine(sf::Vector2f(910.0f, 1.0f));
			rowLine.setPosition(145.0f, y + 26.0f);
			rowLine.setFillColor(sf::Color(64, 94, 76, 110));
			target.draw(rowLine);
		}
	}

	UI::drawButton(target, assets_, matchPrimaryRect(), "New Match",
		UI::contains(matchPrimaryRect(), mouse), false, true, true, 22);
	UI::drawButton(target, assets_, matchMenuRect(), "Menu",
		UI::contains(matchMenuRect(), mouse), false, true, false, 20);
}

}
