#include "AssetCache.h"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <system_error>
#include <vector>

#if defined(__APPLE__)
#include <mach-o/dyld.h>
#elif defined(__linux__)
#include <unistd.h>
#endif

namespace SoftCardDeck {

namespace {

std::string suitFilePart(Suit suit) {
	switch (suit) {
		case Suit::HEARTS: return "hearts";
		case Suit::SPADES: return "spades";
		case Suit::CLUBS: return "clubs";
		case Suit::DIAMONDS: return "diamonds";
	}
	return "unknown";
}

std::string rankFilePart(Rank rank) {
	switch (rank) {
		case Rank::ACE: return "ace";
		case Rank::TWO: return "2";
		case Rank::THREE: return "3";
		case Rank::FOUR: return "4";
		case Rank::FIVE: return "5";
		case Rank::SIX: return "6";
		case Rank::SEVEN: return "7";
		case Rank::EIGHT: return "8";
		case Rank::NINE: return "9";
		case Rank::TEN: return "10";
		case Rank::JACK: return "jack";
		case Rank::QUEEN: return "queen";
		case Rank::KING: return "king";
	}
	return "unknown";
}

std::filesystem::path executableDirectory() {
#if defined(__APPLE__)
	uint32_t size = 0;
	_NSGetExecutablePath(nullptr, &size);
	std::vector<char> buffer(size + 1, '\0');
	if (_NSGetExecutablePath(buffer.data(), &size) == 0) {
		std::error_code ec;
		std::filesystem::path path = std::filesystem::weakly_canonical(
			std::filesystem::path(buffer.data()), ec);
		if (!ec) {
			return path.parent_path();
		}
	}
#elif defined(__linux__)
	std::vector<char> buffer(4096, '\0');
	const ssize_t length = readlink("/proc/self/exe", buffer.data(), buffer.size() - 1);
	if (length > 0) {
		buffer[static_cast<std::size_t>(length)] = '\0';
		return std::filesystem::path(buffer.data()).parent_path();
	}
#endif
	std::error_code ec;
	const std::filesystem::path current = std::filesystem::current_path(ec);
	return ec ? std::filesystem::path(".") : current;
}

}

AssetCache::AssetCache() {
	root_ = findRoot();
	loadFonts();
}

std::string AssetCache::cardFileName(const SaatAath::Card &card) {
	return suitFilePart(card.suit) + "_" + rankFilePart(card.rank) + ".png";
}

bool AssetCache::pathHasAssets(const std::string &candidate) const {
	std::error_code ec;
	const std::filesystem::path root(candidate);
	if (!std::filesystem::is_directory(root, ec)) {
		return false;
	}
	return std::filesystem::exists(root / "abstract.png", ec);
}

std::string AssetCache::findRoot() {
	std::vector<std::string> candidates;
	const char *environmentRoot = std::getenv("SOFTCARD_ASSETS");
	if (environmentRoot != nullptr && environmentRoot[0] != '\0') {
		candidates.push_back(environmentRoot);
	}
	const std::filesystem::path exeDir = executableDirectory();
	candidates.push_back((exeDir / "assets").string());
	candidates.push_back((exeDir.parent_path() / "assets").string());
	std::error_code ec;
	const std::filesystem::path current = std::filesystem::current_path(ec);
	if (!ec) {
		candidates.push_back((current / "assets").string());
		candidates.push_back((current.parent_path() / "assets").string());
	}

	for (const std::string &candidate : candidates) {
		if (pathHasAssets(candidate)) {
			return candidate;
		}
	}
	rootError_ = "Could not find assets/ (looked next to the executable and working directory).";
	std::cerr << rootError_ << " Using fallback path: " << candidates.front() << "\n";
	return candidates.empty() ? "assets" : candidates.front();
}

void AssetCache::loadFonts() {
	const std::filesystem::path root(root_);
	std::vector<std::filesystem::path> regularCandidates = {
		root / "fonts" / "Roboto-Regular.ttf",
		root / "Roboto-Regular.ttf"
	};
	std::vector<std::filesystem::path> boldCandidates = {
		root / "fonts" / "Roboto-Bold.ttf",
		root / "Roboto-Bold.ttf"
	};
	for (const auto &candidate : regularCandidates) {
		if (std::filesystem::exists(candidate) && regularFont_.loadFromFile(candidate.string())) {
			regularLoaded_ = true;
			break;
		}
	}
	for (const auto &candidate : boldCandidates) {
		if (std::filesystem::exists(candidate) && boldFont_.loadFromFile(candidate.string())) {
			boldLoaded_ = true;
			break;
		}
	}
	if (!regularLoaded_) {
		lastError_ = "Could not load fonts/Roboto-Regular.ttf from " + root_;
		std::cerr << lastError_ << "\n";
	}
}

const sf::Texture *AssetCache::loadTextureFile(const std::string &fileName) const {
	if (failedTextures_.count(fileName) != 0) {
		return nullptr;
	}
	auto found = textures_.find(fileName);
	if (found != textures_.end()) {
		return found->second.get();
	}
	const std::filesystem::path fullPath = std::filesystem::path(root_) / fileName;
	auto texture = std::make_unique<sf::Texture>();
	if (!texture->loadFromFile(fullPath.string())) {
		failedTextures_.insert(fileName);
		lastError_ = "Could not load texture: " + fullPath.string();
		std::cerr << lastError_ << "\n";
		return nullptr;
	}
	const sf::Texture *pointer = texture.get();
	textures_.emplace(fileName, std::move(texture));
	return pointer;
}

const sf::Texture *AssetCache::cardTexture(const SaatAath::Card &card) const {
	return loadTextureFile(cardFileName(card));
}

const sf::Texture *AssetCache::backTexture() const {
	return loadTextureFile("abstract.png");
}

const sf::Texture *AssetCache::textureForLegacyPath(const std::string &configuredPath) const {
	const std::filesystem::path path(configuredPath);
	const std::string fileName = path.filename().string();
	if (fileName.empty()) {
		return nullptr;
	}
	return loadTextureFile(fileName);
}

const sf::Font *AssetCache::font() const {
	return regularLoaded_ ? &regularFont_ : nullptr;
}

const sf::Font *AssetCache::boldFont() const {
	if (boldLoaded_) {
		return &boldFont_;
	}
	return regularLoaded_ ? &regularFont_ : nullptr;
}

bool AssetCache::hasFont() const {
	return regularLoaded_;
}

const std::string &AssetCache::assetRoot() const {
	return root_;
}

const std::string &AssetCache::lastError() const {
	return lastError_;
}

AssetCache &sharedAssetCache() {
	static AssetCache cache;
	return cache;
}

}
