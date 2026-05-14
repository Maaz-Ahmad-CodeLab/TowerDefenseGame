#pragma once
#include <SFML/Graphics.hpp>
#include <map>
#include <string>
#include <stdexcept>
using namespace std;

class TextureManager {
public:
	//Returns the single global instance
	static TextureManager& instance(){
		static TextureManager mgr;
		return mgr;
	}

	//Loads all the textures from the disk
	void loadAll(const string& assetDir);
	
	//Retrieves texture by key name
	sf::Texture& get(const string& key);

	//Returns true if a key exists
	bool has(const string& key) const;

private:
	TextureManager() = default;

	map<string, sf::Texture> textures;

	void load(const string& key, const string& path);
};

//This returns a sprite centered at (x, y) scaled so its longest dimension fits within 'size'
//pixels

sf::Sprite makeSprite(const string& key, float x, float y, float size = 32.f);