#pragma once

#include <SFML/Graphics.hpp>

#include "../../games/saat_aath/Types.h"
#include "../shared/AssetCache.h"

namespace SoftCardDeck::SaatAathUI {

sf::FloatRect rulesBackRect();
bool isRulesBackButton(sf::Vector2f mouse);
void drawRulesPage(sf::RenderTarget &target, const AssetCache &assets,
	const SaatAath::GameConfig *activeConfig, sf::Vector2f mouse);

}
