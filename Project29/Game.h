#pragma once
// ================================================================
//  Game.h

//  The Game class owns and controls everything:
//    - The SFML window
//    - The map grid and path waypoints
//    - All enemies and towers (stored as base-class pointers)
//    - The wave manager
//    - The economy (gold) and lives system
//    - All rendering (tiles, sprites, HUD, menus)
//    - All input handling

//  Includes needed:
//    SFML/Graphics.hpp  – window, sprites, shapes, text, font
//    vector / string    – STL containers
//    Entity.h           – base class (needed indirectly via Enemy/Tower)
//    Enemy.h            – Enemy* pointers + all 5 enemy types
//    Tower.h            – Tower* pointers + all 5 tower types
//    WaveManager.h      – SpawnInfo::Type enum + WaveManager class
//    TextureManager.h   – loadAll(), get(), makeSprite()
// ================================================================
#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include "Entity.h"
#include "Tower.h"
#include "WaveManager.h"
#include "TextureManager.h"
using namespace std;

class Game {
private:
	//Window and Font
	sf::RenderWindow window;
	sf::Font font;

	//State machine
	//Controls which screen is hsown and what logic runs each frame.
	enum class State {
		MENU,
		PLAYING,
		PAUSED,
		GAMEOVER,
		WIN
	};
	State state;

	//Map Constants
	//TILE = pixel size of one grid tile (40*40 pixels)
	//COLS = number of tile columns in the map
	//ROWS = number of tile rows in the map
	//UI_WIDTH = width in pixels of the right hand tower panel
	static const int TILE = 40;
	static const int COLS = 25;
	static const int ROWS = 18;
	static const int UI_WIDTH = 200;

	//Map Grid
	//Each cell holds one of:
	// 0 = grass (placeable tile, dark green sprite)
	// 1 = path  (enemy walks here, sandy brown sprite)
	// 2 = start (first tile, green arrow sprite)
	// 3 = exit  (last tile, red X sprite, castle on top)
	// 4 = occupied (grass tile with a tower placed on it)
	int grid[ROWS][COLS];

	//Ordered list of pixel centre positions enemies walk through
	//Built once in  buildPathPoints() by walking the grid sequence
	//Passed as a const pointer to every Enemy constructor
	vector<sf::Vector2f> pathPoints;

	//Game Objects stored as base class pointers
	//This is the core OOP requirement: runtime polymorphism
	//Calling e->move() dispatches to BasicEnemy::move()
	//FastEnemy::move(), etc, at runtime via vtable
	//Same for t->attack() and e->render() / t->render()
	vector<Enemy*>enemies;
	vector<Tower*> towers;

	//Wave System
	//Owns wave definitions and spawn timing
	//Game calls waveManager.update() every frame; it fires callback (spawnEnemy)
	//when it is time to spawn the next time.
	WaveManager waveManager;

	//Economy and Lives
	int gold;
	int lives;

	//Tower Placement
	int selectedTowerType;
	bool placingTower;

	//Frame Timer
	sf::Clock clock;

	//=====Map building helpers=====

	//Copies the static MAP array into the live grid[][]
	void buildMap();

	//Walks the path tile sequence in order and pushes each tile's pixel-center into pathPoints
	void buildPathPoints();

	//=====Main Loop Stages=====

	//Pollls SFML events: window close, key presses, mouse clicks
	void handleEvents();

	//Advances game logic by dt seconds
	//spawns enemies, moves them, fires towers, checks deaths/exits
	void update(float dt);

	//Clears the window and draws the correct screen for the current state, then calls window.display()
	void render();

	//======Per-state render functions======

	//Draws the title screen with controls listed
	void renderMenu();

	//Draws the right-hand tower selection panel with sprite thumbnails, costs, and the enemy legend at the
	//bottom
	void renderTowerPanel();

	//Draws a semi-transparent GAME OVER overlay over renderGame().
	void renderGameOver();

	//Draws a semi-transparent YOU WIN overlay over renderGame().
	void renderWin();

	//=======GamePlay Helpers=======
	//Create a new enemy of the given type at the path start and 
	//appends it to the enemies vector. Called by the WaveManager callback in update().
	void spawnEnemy(SpawnInfo::Type type);

	//Creates a new tower of selectedTowerType at the given tile
	//deducts gold, and marks the tile as occupied (grid = 4).
	void placeTower(int col, int row);

	//Scans dead enemies for SplitterEnemies whose shoudlSplit()
	//flag is true, then spawns two BasicEnemies in their place
	void handleSplits();

	//Returns true if the tile at (col, row) is empty grass (grid == 0)
	//Used to prevent towers being placed on the path or occupied tiles.
	bool isTileOpen(int col, int row) const;

	//Returns the pixel position of the centre of the tile (col, row)
	sf::Vector2f tileCenter(int col, int row) const;

	//======UI Helpers======
	//Draws an sf::Text string at (x, y) with the given size and colour
	//Uses the loaded font and is called by render functions for the text
	void drawText(const string& str, float x, float y, unsigned charSize, sf::Color color = sf::Color::White);

    //Returns the gold cost for the given tower type index (0-4)
	int towerCost(int type) const;

	//Returns the display name of the given tower type index (0-4)
	string towerName(int type) const;

	//Returns the TextureManager key for the given towwr type index
	//e.g type 0 -> : "tower_cannon"
	string towerSpriteKey(int type) const;

public:
	//Constructor: creates the window, loads all textures via
	//TextureManager, loads the font, and builds the map
	Game();

	//Destructor will delte all heap-allocated Enemy* and Tower*
	//pointers to prevent memory leaks.
	~Game();

	//Enters the main game loop. Returns only when the window closes
	void run();
};
