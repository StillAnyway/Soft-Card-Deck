#include "RulesPage.h"

#include "../shared/UI.h"

namespace SoftCardDeck::SaatAathUI {

sf::FloatRect rulesBackRect() {
	return sf::FloatRect(490.0f, 780.0f, 220.0f, 46.0f);
}

bool isRulesBackButton(sf::Vector2f mouse) {
	return UI::contains(rulesBackRect(), mouse);
}

void drawRulesPage(sf::RenderTarget &target, const AssetCache &assets,
	const SaatAath::GameConfig *activeConfig, sf::Vector2f mouse) {
	sf::RectangleShape background(sf::Vector2f(1200.0f, 850.0f));
	background.setFillColor(sf::Color(13, 46, 34));
	target.draw(background);
	UI::drawPanel(target, sf::FloatRect(0.0f, 0.0f, 1200.0f, 64.0f),
		sf::Color(7, 26, 20), sf::Color(80, 112, 96), 1.0f);
	UI::drawText(target, assets, "How to Play Saat Aath (7-8)", 32, 600.0f, 22.0f,
		sf::Color(250, 238, 202), UI::Align::Center, true);

	const bool specialSevens = activeConfig != nullptr ? activeConfig->specialSevens : true;
	const bool exchangeAvailable = activeConfig == nullptr
		|| (activeConfig->mode == SaatAath::GameMode::Match && activeConfig->exchangeEnabled);

	std::string left;
	left += "GOAL: 15 tricks. Dealer target is 7; caller target is 8. "
		"Delta = tricks - target. Positive delta wins the round; 7-8 is a draw. "
		"The margin matters, so play all 15 tricks.\n\n";
	left += "CARDS: 30 cards. Hearts/Spades: A K Q J 10 9 8 7. "
		"Clubs/Diamonds: A K Q J 10 9 8. No 2-6, no jokers.\n\n";
	left += "TRUMP: The caller picks one of four suits after any exchange, "
		"using only the five private cards.\n\n";
	left += "SEVENS: Standard rule: 7H and 7S are permanent top trumps "
		"(7H highest, then 7S). Their effective suit is always the called trump, "
		"even when led, and they outrank every ace. Ordinary variant: both sevens "
		"keep their printed suits and rank below 8.\n\n";
	left += "DEAL: Each player gets 5 private cards and 5 fixed stacks, each with "
		"a covered bottom and an exposed top. Play only private cards and exposed tops. "
		"Playing a top reveals its covered bottom after the trick resolves. "
		"Stacks are never refilled.";

	std::string right;
	right += "PLAY: Caller leads the first trick; each winner leads next. Follow the "
		"lead's effective suit if you can, from hand or exposed tops. Otherwise play "
		"any card; cutting is optional. You never have to beat the lead. Highest card "
		"in the led effective suit wins unless cut by trump.\n\n";
	right += "MATCH: Four rounds, alternating dealer/caller roles. Signed deltas "
		"accumulate by player identity. Equal totals draw. Quick Game is one round "
		"with no cumulative score.\n\n";
	if (exchangeAvailable) {
		right += "EXCHANGE: In a Match with exchange on, the previous winner pulls one "
			"blind card per positive delta point from the loser's five-card hand, then "
			"returns one of the other five (not the newly drawn card). Hands return to "
			"five. Draws earn nothing, Quick Game carries nothing, and there is no "
			"exchange after the final round.\n\n";
	}
	else {
		right += "EXCHANGE: Disabled for this setup. No cards are pulled between rounds.\n\n";
	}
	if (specialSevens) {
		right += "CURRENT SETUP: Standard special sevens are ON; both are marked TOP on their cards.\n\n";
	}
	else {
		right += "CURRENT SETUP: Ordinary sevens. 7H is a heart and 7S is a spade; neither is a permanent trump.\n\n";
	}
	right += "CONTROLS: Click highlighted cards. Click a suit button to call trump. "
		"During exchange, click a back to pull, then one of your other cards to return "
		"(not the new card). Rules/Menu are in the top bar.";

	sf::RectangleShape divider(sf::Vector2f(1.0f, 640.0f));
	divider.setPosition(600.0f, 100.0f);
	divider.setFillColor(sf::Color(76, 108, 92));
	target.draw(divider);

	UI::drawWrappedText(target, assets, left, 16, 54.0f, 92.0f, 520.0f, 21.0f,
		sf::Color(228, 236, 226), false);
	UI::drawWrappedText(target, assets, right, 16, 626.0f, 92.0f, 520.0f, 21.0f,
		sf::Color(228, 236, 226), false);

	const bool hovered = UI::contains(rulesBackRect(), mouse);
	UI::drawButton(target, assets, rulesBackRect(), "Back", hovered, false, true, true, 20);
}

}
