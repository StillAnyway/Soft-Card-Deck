#pragma once

#include <SFML/Graphics.hpp>
#include <string>

#include "../../games/saat_aath/Bot.h"
#include "../../games/saat_aath/Game.h"
#include "../shared/AssetCache.h"

namespace SoftCardDeck {

class SaatAathView {
public:
	explicit SaatAathView(AssetCache &assets);

	void openSetup();
	void handleEvent(const sf::Event &event, sf::Vector2f mouse);
	void update(float deltaSeconds);
	void render(sf::RenderTarget &target, sf::Vector2f mouse);
	bool consumeRequestMenu();

private:
	enum class SubScreen {
		Setup,
		Playing,
		RoundResult,
		MatchResult
	};

	enum class PendingAction {
		None,
		ChooseTrump,
		ExchangePull,
		ExchangeReturn,
		Play,
		AdvanceTrick
	};

	void resetPending();
	void setToast(const std::string &message);
	void startNewGame();
	void startNextRoundOrAcknowledge();
	void handleSetupClick(sf::Vector2f mouse);
	void handlePlayingClick(sf::Vector2f mouse, const SaatAath::PlayerObservation &obs);
	void handleResultClick(sf::Vector2f mouse);

	PendingAction requiredPending(const SaatAath::PlayerObservation &obs) const;
	float pendingDelay(PendingAction action, const SaatAath::PlayerObservation &obs) const;
	void executePending();
	void syncSubScreen();

	void renderSetup(sf::RenderTarget &target, sf::Vector2f mouse);
	void renderPlaying(sf::RenderTarget &target, sf::Vector2f mouse);
	void renderRoundResult(sf::RenderTarget &target, sf::Vector2f mouse);
	void renderMatchResult(sf::RenderTarget &target, sf::Vector2f mouse);

	AssetCache &assets_;
	SaatAath::Game game_;
	SaatAath::Bot bot_;
	SubScreen subScreen_ = SubScreen::Setup;
	SaatAath::GameConfig setupConfig_;
	bool showRules_ = false;
	bool requestMenu_ = false;

	PendingAction pending_ = PendingAction::None;
	SaatAath::Phase pendingPhase_ = SaatAath::Phase::Idle;
	float pendingTimer_ = 0.0f;
	std::string toast_;
	float toastTimer_ = 0.0f;
};

}
