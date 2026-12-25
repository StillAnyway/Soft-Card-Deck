#pragma once

#include <SFML/Graphics.hpp>
#include <map>
#include <memory>
#include <set>
#include <string>

#include "../../games/saat_aath/Types.h"

namespace SoftCardDeck {

class AssetCache {
public:
	AssetCache();

	const sf::Texture *cardTexture(const SaatAath::Card &card) const;
	const sf::Texture *backTexture() const;
	const sf::Texture *textureForLegacyPath(const std::string &configuredPath) const;
	const sf::Font *font() const;
	const sf::Font *boldFont() const;
	bool hasFont() const;
	const std::string &assetRoot() const;
	const std::string &lastError() const;

	static std::string cardFileName(const SaatAath::Card &card);

private:
	std::string findRoot();
	bool pathHasAssets(const std::string &candidate) const;
	const sf::Texture *loadTextureFile(const std::string &fileName) const;
	void loadFonts();

	std::string root_;
	mutable std::map<std::string, std::unique_ptr<sf::Texture>> textures_;
	mutable std::set<std::string> failedTextures_;
	sf::Font regularFont_;
	sf::Font boldFont_;
	bool regularLoaded_ = false;
	bool boldLoaded_ = false;
	std::string rootError_;
	mutable std::string lastError_;
};

AssetCache &sharedAssetCache();

}
