#include "TextureManager.h"
#include <iostream>

void TextureManager::load(const string& key, const string& path) {
	sf::Texture tex;
	if (!tex.loadFromFile(path)) {
		cerr << "[TextureManager] WARNING: could not load: " << path << "\n";

		//Create a 32x32 magenta fallback texture so that the game still runs
		sf::Image img;
		img.create(32, 32, sf::Color::Magenta);
		tex.loadFromImage(img);
	}
	tex.setSmooth(true);
	textures[key] = std::move(tex);
}

void TextureManager::loadAll(const string& dir) {
	//Tile sprites
	load("tile_grass", dir + "tile_grass.png");
	load("tile_path", dir + "tile_path.png");
	load("tile_start", dir + "tile_start.png");
	load("tile_exit", dir + "tile_exit.png");

	//Enemy sprites
	load("enemy_basic", dir + "enemy_basic.png");
	load("enemy_fast", dir + "enemy_tank.png");
	load("enemy_tank", dir + "enemy_tank.png");
	load("enemy_flying", dir + "enemy_flying.png");
	load("enemy_splitter", dir + "enemy_splitter.png");

	//Base / defended area
	load("proj_cannon", dir + "proj_cannon.png");
	load("proj_sniper", dir + "proj_sniper.png");
	load("proj_mg", dir + "proj_mg.png");
	load("proj_lightning", dir + "proj_lightning.png");

	//UI icons
	load("ui_heart", dir + "ui_heart.png");
	load("ui_coin", dir + "ui_coin.png");

	cout << "[TextureManager] Loaded " << textures.size() << " textures from " << dir << "\n";

}

sf::Texture& TextureManager::get(const string& key) {
	auto it = textures.find(key);
	if (it == textures.end()) {
		//We have to return the first texture as emergency fallback
		cerr << "[TextureManager] Key not found: " << key << "\n";
		return textures.begin()->second;
	}
	return it->second;
}

bool TextureManager::has(const string& key)const {
	return textures.count(key) > 0;
}

//Free Helper
sf::Sprite makeSprite(const string& key, float x, float y, float size) {
	sf::Sprite spr(TextureManager::instance().get(key));
	auto bounds = spr.getLocalBounds();
	float scale = size / max(bounds.width, bounds.height);
	spr.setScale(scale, scale);

	//Centre the sprite on (x, y)
	spr.setOrigin(bounds.width / 2.f, bounds.height / 2.f);
	spr.setPosition(x, y);
	return spr;
}