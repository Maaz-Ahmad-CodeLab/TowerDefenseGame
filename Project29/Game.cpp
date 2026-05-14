#include "Game.h"
#include "TextureManager.h"   // TextureManager::instance().loadAll() + makeSprite()
#include <cmath>              // std::min (for dt clamping)
#include <algorithm>          // std::abs
#include <sstream>            // std::ostringstream (for win screen gold text)
#include <iostream>           // std::cerr (font load warning)
#include <fstream>            // std::ifstream (for asset path detection)
#include <filesystem>         // std::filesystem::current_path (C++17)

// ----------------------------------------------------------------
//  getAssetsPath()
//
//  On Windows the working directory when double-clicking an .exe
//  or running from Visual Studio can vary. This function tries
//  several candidate paths for the assets/ folder so the game
//  finds its textures regardless of how it is launched.
// ----------------------------------------------------------------
static std::string getAssetsPath() {
    // List of candidate paths to try, in order of preference
    const std::vector<std::string> candidates = {
        "assets/",           // next to .exe (most common)
        "assets\\",          // Windows backslash variant
        "../assets/",        // one level up (Visual Studio project dir)
        "../../assets/",     // two levels up
        "../../../assets/",  // three levels up (some VS configs)
    };

    for (const auto& path : candidates) {
        // Test by checking if a known file exists in this path
        std::string testFile = path + "tile_grass.png";
        std::ifstream f(testFile);
        if (f.good()) {
            std::cout << "[Game] Found assets at: " << path << "\n";
            return path;
        }
    }

    // Last resort: print current directory and return default
    std::cerr << "[Game] WARNING: Could not find assets/ folder.\n";
    std::cerr << "[Game] Current working directory: "
        << std::filesystem::current_path() << "\n";
    std::cerr << "[Game] Please place the assets/ folder next to the .exe\n";
    return "assets/";
}

// ================================================================
//  MAP LAYOUT
//
//  A 25-column x 18-row grid stored as a plain 2D int array.
//  Tile values:
//    0 = grass  (dark green tile — towers can be placed here)
//    1 = path   (sandy brown tile — enemies walk here)
//    2 = start  (green arrow tile — enemies spawn here)
//    3 = exit   (red X tile — castle sprite drawn on top)
//
//  The path snakes across the map left-to-right, then bends
//  downward repeatedly until it reaches the exit at row 14, col 24.
//
//  Value 4 is assigned at runtime when the player places a tower
//  on a grass tile, so that tile becomes non-placeable.
// ================================================================
static const int MAP[18][25] = {
    //   0  1  2  3  4  5  6  7  8  9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, // row 0
        {2, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, // row 1  start→right
        {0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, // row 2  bend down
        {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0}, // row 3  right
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0}, // row 4  bend down
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0}, // row 5  right
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0}, // row 6  bend down
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0}, // row 7
        {0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0}, // row 8  left (long)
        {0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, // row 9  bend down
        {0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, // row 10
        {0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0}, // row 11 right
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0}, // row 12 bend down
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0}, // row 13
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 3}, // row 14 right → EXIT
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, // row 15
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, // row 16
        {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, // row 17
};


// ================================================================
//  CONSTRUCTOR
//
//  Order of operations is important:
//    1. Create the SFML window
//    2. Load ALL textures via TextureManager BEFORE anything tries
//       to draw — enemies and towers need textures from the start
//    3. Load the font for text rendering
//    4. Build the map grid from the static MAP array
//    5. Build the ordered path waypoint list
// ================================================================
Game::Game()
    : window(sf::VideoMode(COLS* TILE + UI_WIDTH, ROWS* TILE),
        "Tower Defense – OOP Project"),
    state(State::MENU),
    gold(200),
    lives(20),
    selectedTowerType(0),
    placingTower(false)
{
    window.setFramerateLimit(60);

    // ── Step 1: Load all textures ──────────────────────────────
    // Try multiple candidate paths so the game finds assets/
    // whether run from Visual Studio, double-clicked, or command line.
    {
        const std::vector<std::string> assetCandidates = {
            "assets/",
            "assets\\",
            "../assets/",
            "../../assets/",
            "../../../assets/"
        };
        std::string foundPath = "assets/";
        for (const auto& path : assetCandidates) {
            std::ifstream test(path + "tile_grass.png");
            if (test.good()) { foundPath = path; break; }
        }
        std::cout << "[Game] Loading assets from: " << foundPath << "\n";
        TextureManager::instance().loadAll(foundPath);
    }

    // ── Step 2: Load font ──────────────────────────────────────
    // Try multiple locations including Windows Fonts folder.
    if (!font.loadFromFile("arial.ttf"))
        if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf"))
            if (!font.loadFromFile("C:\\Windows\\Fonts\\arial.ttf"))
                if (!font.loadFromFile("/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf"))
                    if (!font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"))
                        if (!font.loadFromFile("/System/Library/Fonts/Helvetica.ttc"))
                            std::cerr << "[Game] WARNING: No font found. "
                            "Copy arial.ttf into the same folder as the .exe\n";

    // ── Step 3: Build map and path ─────────────────────────────
    buildMap();
    buildPathPoints();
}


// ================================================================
//  DESTRUCTOR
//
//  All enemies and towers are allocated with 'new' throughout the
//  game. We own them and must delete them to avoid memory leaks.
//  STL vector does NOT delete raw pointers automatically.
// ================================================================
Game::~Game() {
    for (auto* e : enemies) delete e;
    for (auto* t : towers)  delete t;
}


// ================================================================
//  MAP BUILDING
// ================================================================

// Copies the static compile-time MAP array into the live grid.
// grid[][] can be modified at runtime (e.g. grid[row][col] = 4
// when a tower is placed), which the static MAP cannot.
void Game::buildMap() {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            grid[r][c] = MAP[r][c];
}

// Builds the ordered list of pixel-centre positions that enemies
// follow. The sequence below lists every (row, col) tile in path
// order — matching the snake layout in the MAP array above.
// tileCenter(col, row) converts each tile to a pixel position.
void Game::buildPathPoints() {
    using P = std::pair<int, int>;   // (row, col) pair

    std::vector<P> sequence = {
        // Row 1: spawn (col 0) → right to col 8
        {1,0},{1,1},{1,2},{1,3},{1,4},{1,5},{1,6},{1,7},{1,8},
        // Col 8: bend down rows 2-3
        {2,8},{3,8},
        // Row 3: right cols 9-15
        {3,9},{3,10},{3,11},{3,12},{3,13},{3,14},{3,15},
        // Col 15: bend down rows 4-5
        {4,15},{5,15},
        // Row 5: right cols 16-22
        {5,16},{5,17},{5,18},{5,19},{5,20},{5,21},{5,22},
        // Col 22: bend down rows 6-8
        {6,22},{7,22},{8,22},
        // Row 8: left from col 21 back to col 3
        {8,21},{8,20},{8,19},{8,18},{8,17},{8,16},{8,15},
        {8,14},{8,13},{8,12},{8,11},{8,10},{8,9},{8,8},
        {8,7},{8,6},{8,5},{8,4},{8,3},
        // Col 3: bend down rows 9-11
        {9,3},{10,3},{11,3},
        // Row 11: right cols 4-16
        {11,4},{11,5},{11,6},{11,7},{11,8},{11,9},{11,10},
        {11,11},{11,12},{11,13},{11,14},{11,15},{11,16},
        // Col 16: bend down rows 12-14
        {12,16},{13,16},{14,16},
        // Row 14: right cols 17-24 (exit)
        {14,17},{14,18},{14,19},{14,20},{14,21},{14,22},{14,23},{14,24},
    };

    pathPoints.clear();
    for (int i = 0; i < (int)sequence.size(); i++) {
        int r = sequence[i].first;
        int c = sequence[i].second;
        pathPoints.push_back(tileCenter(c, r));
    }
}

// Returns the pixel coordinate of the centre of tile (col, row).
// Each tile is TILE×TILE pixels, so centre = (col*TILE + TILE/2).
sf::Vector2f Game::tileCenter(int col, int row) const {
    return { col * TILE + TILE / 2.f,
             row * TILE + TILE / 2.f };
}

// Returns true only if the tile is value 0 (empty grass).
// Path tiles (1,2,3) and occupied tiles (4) return false.
// Used in handleEvents() before placing a tower.
bool Game::isTileOpen(int col, int row) const {
    if (col < 0 || col >= COLS || row < 0 || row >= ROWS) return false;
    return grid[row][col] == 0;
}


// ================================================================
//  MAIN LOOP
//
//  Runs until window.close() is called.
//  Each iteration:
//    1. Measure delta-time (clamped to 50ms to prevent spiral-of-death)
//    2. Handle SFML events (input)
//    3. Update game logic (only when PLAYING)
//    4. Render the current frame
// ================================================================
void Game::run() {
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        dt = std::min(dt, 0.05f);   // clamp: if dt > 50ms something stalled

        handleEvents();

        if (state == State::PLAYING)
            update(dt);

        render();
    }
}


// ================================================================
//  EVENT HANDLING
//
//  Processes all SFML events queued since the last frame.
//  Handles:
//    - Window close (X button)
//    - ESC: pause/unpause or quit from menu
//    - ENTER: start game / restart after game over or win
//    - Keys 1-5: select tower type and enter placement mode
//    - N: manually start the next wave
//    - Left click on map: place the selected tower
//    - Right click: cancel tower placement
//    - Left click on UI panel: select tower type via button
// ================================================================
void Game::handleEvents() {
    sf::Event ev;
    while (window.pollEvent(ev)) {

        // ── Window closed ─────────────────────────────────────
        if (ev.type == sf::Event::Closed)
            window.close();

        // ── Keyboard input ────────────────────────────────────
        if (ev.type == sf::Event::KeyPressed) {

            // ESC: pause ↔ unpause, or quit from menu
            if (ev.key.code == sf::Keyboard::Escape) {
                if (state == State::PLAYING) state = State::PAUSED;
                else if (state == State::PAUSED)  state = State::PLAYING;
                else if (state == State::MENU)    window.close();
            }

            // ENTER: start or restart
            if (ev.key.code == sf::Keyboard::Enter) {
                if (state == State::MENU) {
                    state = State::PLAYING;
                    waveManager.startNextWave();   // kick off wave 1
                }
                if (state == State::GAMEOVER || state == State::WIN) {
                    // Full reset: delete all objects and reinitialise
                    for (auto* e : enemies) delete e;
                    for (auto* t : towers)  delete t;
                    enemies.clear();
                    towers.clear();
                    gold = 200;
                    lives = 20;
                    selectedTowerType = 0;
                    placingTower = false;
                    buildMap();                    // reset grid (remove placed towers)
                    waveManager = WaveManager();
                    state = State::PLAYING;
                    waveManager.startNextWave();
                }
            }

            // Keys 1-5: select tower type and enter placement mode
            if (ev.key.code >= sf::Keyboard::Num1 &&
                ev.key.code <= sf::Keyboard::Num5) {
                selectedTowerType = ev.key.code - sf::Keyboard::Num1;
                placingTower = true;
            }

            // N: start next wave (only when no wave is currently active)
            if (ev.key.code == sf::Keyboard::N && state == State::PLAYING) {
                if (!waveManager.isWaveActive() && !waveManager.allWavesDone())
                    waveManager.startNextWave();
            }
        }

        // ── Mouse input (only while PLAYING) ─────────────────
        if (state == State::PLAYING &&
            ev.type == sf::Event::MouseButtonPressed) {

            int mx = ev.mouseButton.x;
            int my = ev.mouseButton.y;

            // Left click on the MAP area: place the selected tower
            if (ev.mouseButton.button == sf::Mouse::Left && placingTower) {
                int col = mx / TILE;
                int row = my / TILE;
                // Only place if within the map grid and on an open grass tile
                if (col < COLS && row < ROWS && isTileOpen(col, row))
                    placeTower(col, row);
            }

            // Right click: cancel placement mode
            if (ev.mouseButton.button == sf::Mouse::Right)
                placingTower = false;

            // Left click on the UI PANEL (right side): select tower type
            int panelX = COLS * TILE;
            if (mx >= panelX && ev.mouseButton.button == sf::Mouse::Left) {
                // Tower buttons are spaced 58px apart starting at y = 66
                for (int i = 0; i < 5; ++i) {
                    float btnTop = 66.f + i * 58.f;
                    if (my >= btnTop && my < btnTop + 50.f) {
                        selectedTowerType = i;
                        placingTower = true;
                    }
                }
            }
        }
    }
}


// ================================================================
//  UPDATE  (called every frame while state == PLAYING)
//
//  Order matters here:
//    1. Wave manager tries to spawn the next scheduled enemy
//    2. Reset all enemy speeds (SlowTower re-applies each frame)
//    3. All towers attack (may apply slow, fire projectiles, chain lightning)
//    4. All enemies move (AFTER slow is applied this frame)
//    5. Check if any enemy reached the exit → deduct life
//    6. Handle SplitterEnemy deaths → spawn BasicEnemy children
//    7. Collect gold from dead enemies, delete them, remove from vector
//    8. Check game-over (lives == 0) and win (all waves + enemies gone)
// ================================================================
void Game::update(float dt) {

    // ── 1. Wave spawning ──────────────────────────────────────
    // waveManager.update() counts down its internal timer.
    // When it fires, it calls our lambda with the enemy type to spawn.
    // spawnX / spawnY are ignored; spawnEnemy() always uses pathPoints[0].
    waveManager.update(dt,
        [this](SpawnInfo::Type type, float /*spawnX*/, float /*spawnY*/) {
            spawnEnemy(type);
        },
        pathPoints[0].x, pathPoints[0].y);

    // ── 2. Reset all enemy speeds ─────────────────────────────
    // SlowTower::attack() will re-apply its slow this frame.
    // Resetting first ensures enemies outside the aura get
    // their normal speed back automatically.
    for (Enemy* e : enemies)
        if (e && e->isAlive()) e->resetSpeed();

    // ── 3. Towers attack  (polymorphic dispatch via Tower*) ───
    // attack() is pure virtual in Tower; the vtable dispatches to
    // CannonTower::attack(), SlowTower::attack(), etc.
    // updateProjectiles() moves existing bullets and checks hits.
    for (Tower* t : towers) {
        t->attack(enemies, dt);
        t->updateProjectiles(dt, enemies);
    }

    // ── 4. Enemies move  (polymorphic dispatch via Enemy*) ────
    // move() is pure virtual in Enemy; dispatches to
    // BasicEnemy::move(), FlyingEnemy::move(), etc.
    // Speed has already been modified by SlowTower this frame.
    for (Enemy* e : enemies)
        if (e && e->isAlive()) e->move(dt);

    // ── 5. Check for enemies that reached the exit ────────────
    // reachedEnd() returns true when pathIndex >= path->size().
    // We mark the enemy dead (so it doesn't award gold) and
    // deduct a life from the player.
    for (Enemy* e : enemies) {
        if (e && e->isAlive() && e->reachedEnd()) {
            lives--;
            e->setAlive(false);   // marks for removal; NO gold awarded
        }
    }

    // ── 6. Handle SplitterEnemy deaths ───────────────────────
    // Must happen BEFORE we delete dead enemies below,
    // so we can still read getPathIndex() from the dead splitter.
    handleSplits();

    // ── 7. Collect gold, delete dead enemies ─────────────────
    // Iterate backwards so erasing doesn't invalidate indices.
    for (int i = (int)enemies.size() - 1; i >= 0; --i) {
        if (!enemies[i]->isAlive()) {
            gold += enemies[i]->getGoldReward();   // award gold for kills
            delete enemies[i];                     // free heap memory
            enemies.erase(enemies.begin() + i);   // remove from vector
        }
    }

    // ── 8. Win / lose conditions ──────────────────────────────
    if (lives <= 0) {
        lives = 0;
        state = State::GAMEOVER;
    }

    // Win: all waves done, wave manager not active, and no enemies left
    if (waveManager.allWavesDone() &&
        !waveManager.isWaveActive() &&
        enemies.empty()) {
        state = State::WIN;
    }
}

// Spawns a new enemy of the given type at the first path waypoint.
// The enemy is stored as an Enemy* — polymorphism in action:
// a BasicEnemy*, FastEnemy*, etc. is implicitly upcast to Enemy*.
void Game::spawnEnemy(SpawnInfo::Type type) {
    float sx = pathPoints[0].x;
    float sy = pathPoints[0].y;

    Enemy* e = nullptr;
    switch (type) {
    case SpawnInfo::BASIC:    e = new BasicEnemy(sx, sy, &pathPoints); break;
    case SpawnInfo::FAST:     e = new FastEnemy(sx, sy, &pathPoints); break;
    case SpawnInfo::TANK:     e = new TankEnemy(sx, sy, &pathPoints); break;
    case SpawnInfo::FLYING:   e = new FlyingEnemy(sx, sy, &pathPoints); break;
    case SpawnInfo::SPLITTER: e = new SplitterEnemy(sx, sy, &pathPoints); break;
    }
    if (e) enemies.push_back(e);
}

// Checks every dead enemy to see if it is a SplitterEnemy with
// shouldSplit() == true. If so, spawns two BasicEnemies at the
// same path index position. Uses dynamic_cast to safely downcast
// the Enemy* to SplitterEnemy*.
void Game::handleSplits() {
    std::vector<Enemy*> newEnemies;

    for (Enemy* e : enemies) {
        if (!e->isAlive()) {
            // dynamic_cast returns nullptr if e is NOT a SplitterEnemy
            SplitterEnemy* sp = dynamic_cast<SplitterEnemy*>(e);
            if (sp && sp->shouldSplit()) {
                // Spawn children at the splitter's current path position
                int idx = sp->getPathIndex();
                idx = std::max(0, std::min(idx, (int)pathPoints.size() - 1));
                float bx = pathPoints[idx].x;
                float by = pathPoints[idx].y;
                newEnemies.push_back(new BasicEnemy(bx, by, &pathPoints));
                newEnemies.push_back(new BasicEnemy(bx, by, &pathPoints));
            }
        }
    }

    // Add the new BasicEnemies to the main list
    for (Enemy* e : newEnemies)
        enemies.push_back(e);
}

// Places the currently selected tower type on tile (col, row).
// Checks:
//   - Player can afford it (gold >= cost)
//   - No existing tower already occupies this tile
// On success: allocates the tower with new, stores as Tower*,
// deducts gold, and marks the grid tile as occupied (4).
void Game::placeTower(int col, int row) {
    int cost = towerCost(selectedTowerType);
    if (gold < cost) return;   // can't afford — silently do nothing

    // Check for an existing tower at this tile centre
    float cx = tileCenter(col, row).x;
    float cy = tileCenter(col, row).y;
    for (Tower* t : towers) {
        if (std::abs(t->getX() - cx) < 2.f &&
            std::abs(t->getY() - cy) < 2.f)
            return;   // tile already occupied by a tower
    }

    // Allocate the correct concrete subclass.
    // Stored as Tower* — polymorphic attack() and render() calls
    // will dispatch to the correct subclass at runtime.
    Tower* newTower = nullptr;
    switch (selectedTowerType) {
    case 0: newTower = new CannonTower(cx, cy); break;
    case 1: newTower = new SniperTower(cx, cy); break;
    case 2: newTower = new MachineGunTower(cx, cy); break;
    case 3: newTower = new SlowTower(cx, cy); break;
    case 4: newTower = new LightningTower(cx, cy); break;
    }

    if (newTower) {
        towers.push_back(newTower);   // store as Tower* (polymorphism)
        gold -= cost;
        grid[row][col] = 4;           // mark tile as occupied
    }
}


// ================================================================
//  TOWER PANEL HELPERS
// ================================================================

// Returns the gold cost for each tower type (index 0-4).
int Game::towerCost(int type) const {
    const int costs[] = { 100, 125, 80, 90, 150 };
    return (type >= 0 && type < 5) ? costs[type] : 100;
}

// Returns the display name for each tower type.
std::string Game::towerName(int type) const {
    const char* names[] = { "Cannon","Sniper","MachineGun","Slow","Lightning" };
    return (type >= 0 && type < 5) ? names[type] : "?";
}

// Returns the TextureManager key for each tower's sprite.
// Must match exactly what TextureManager::loadAll() registered.
std::string Game::towerSpriteKey(int type) const {
    const char* keys[] = {
        "tower_cannon",
        "tower_sniper",
        "tower_machinegun",
        "tower_slow",
        "tower_lightning"
    };
    return (type >= 0 && type < 5) ? keys[type] : "tower_cannon";
}


// ================================================================
//  RENDERING
//
//  render() dispatches to the correct screen based on state.
//  GAMEOVER and WIN both render the game underneath their overlay.
// ================================================================
void Game::render() {
    window.clear(sf::Color(20, 20, 30));

    switch (state) {
    case State::MENU:
        renderMenu();
        break;
    case State::PLAYING:
    case State::PAUSED:
        renderGame();
        break;
    case State::GAMEOVER:
        renderGame();
        renderGameOver();
        break;
    case State::WIN:
        renderGame();
        renderWin();
        break;
    }

    window.display();
}


// ================================================================
//  RENDER MENU
//
//  Full-screen title screen drawn before the game starts.
//  Shows the game title, subtitle, control guide, and start prompt.
// ================================================================
void Game::renderMenu() {
    window.clear(sf::Color(10, 18, 28));

    // Dark overlay to make text more readable
    sf::RectangleShape overlay(
        sf::Vector2f((float)(COLS * TILE + UI_WIDTH), (float)(ROWS * TILE)));
    overlay.setFillColor(sf::Color(0, 0, 0, 80));
    window.draw(overlay);

    float cx = (COLS * TILE) / 2.f;
    float cy = (ROWS * TILE) / 2.f;

    // Title and subtitle
    drawText("TOWER DEFENSE", cx - 165, cy - 135, 50, sf::Color(255, 200, 50));
    drawText("OOP Project  –  SFML", cx - 105, cy - 75, 18, sf::Color(160, 160, 200));

    // Controls section
    drawText("Controls:", cx - 135, cy - 30, 16, sf::Color(100, 220, 255));
    drawText("Keys 1-5     Select tower type", cx - 150, cy + 2, 15);
    drawText("Left Click   Place tower on grass", cx - 150, cy + 24, 15);
    drawText("N            Start next wave", cx - 150, cy + 46, 15);
    drawText("ESC          Pause / Unpause", cx - 150, cy + 68, 15);
    drawText("Right Click  Cancel placement", cx - 150, cy + 90, 15);

    // Start prompt
    drawText("Press ENTER to Start", cx - 120, cy + 135, 22, sf::Color(80, 255, 120));
}


// ================================================================
//  RENDER GAME
//
//  Draws the full playing field every frame:
//    1. All map tiles (using TextureManager sprites)
//    2. Castle base sprite at the exit tile
//    3. Ghost tower preview (follows the mouse in placement mode)
//    4. All placed towers (polymorphic Tower::render())
//    5. All projectiles in flight
//    6. All living enemies (polymorphic Enemy::render())
//    7. HUD bar (top of map)
//    8. Tower selection panel (right side)
//    9. "Press N" prompt between waves
//   10. PAUSED overlay (if paused)
// ================================================================
void Game::renderGame() {

    // ── 1. Draw all map tiles ─────────────────────────────────
    // Each tile value maps to a sprite key; the sprite is scaled
    // to fill exactly one TILE×TILE pixel square.
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            float tx = (float)c * TILE;
            float ty = (float)r * TILE;

            // Choose the correct sprite key from the tile value
            std::string key;
            switch (grid[r][c]) {
            case 0:              // grass (empty)
            case 4:  key = "tile_grass"; break;  // grass with tower on it
            case 1:  key = "tile_path";  break;
            case 2:  key = "tile_start"; break;
            case 3:  key = "tile_exit";  break;
            default: key = "tile_grass"; break;
            }

            // Get the texture directly from TextureManager and scale to tile size
            sf::Sprite tileSpr(TextureManager::instance().get(key));
            auto bounds = tileSpr.getLocalBounds();
            tileSpr.setScale((float)TILE / bounds.width,
                (float)TILE / bounds.height);
            tileSpr.setPosition(tx, ty);
            window.draw(tileSpr);
        }
    }

    // ── 2. Castle base sprite at the exit tile ────────────────
    // Exit tile is at row 14, col 24.
    // makeSprite() centres the sprite on the tile centre pixel.
    {
        float bx = 24 * TILE + TILE / 2.f;
        float by = 14 * TILE + TILE / 2.f;
        sf::Sprite base = makeSprite("base", bx, by, 72.f);
        window.draw(base);
    }

    // ── 3. Ghost tower preview (placement mode) ───────────────
    // While the player is choosing where to place a tower, draw
    // a semi-transparent preview sprite under the mouse cursor.
    // Green tint = valid tile, red tint = invalid tile.
    if (placingTower && state == State::PLAYING) {
        sf::Vector2i mousePos = sf::Mouse::getPosition(window);
        int col = mousePos.x / TILE;
        int row = mousePos.y / TILE;

        // Only draw preview if the mouse is over the map area
        if (col >= 0 && col < COLS && row >= 0 && row < ROWS) {
            bool canPlace = isTileOpen(col, row) &&
                gold >= towerCost(selectedTowerType);

            sf::Sprite ghost = makeSprite(
                towerSpriteKey(selectedTowerType),
                col * TILE + TILE / 2.f,
                row * TILE + TILE / 2.f,
                36.f);

            // Green = can place, Red = cannot place
            ghost.setColor(canPlace ? sf::Color(255, 255, 255, 140)
                : sf::Color(255, 80, 80, 140));
            window.draw(ghost);
        }
    }

    // ── 4. Towers (polymorphic render via Tower*) ─────────────
    // Tower::render() is virtual; dispatches to each subclass.
    // Each tower draws its range ring and its sprite.
    for (Tower* t : towers)
        t->render(window);

    // ── 5. Projectiles in flight ──────────────────────────────
    // Rendered separately after towers so they draw on top.
    for (Tower* t : towers)
        t->renderProjectiles(window);

    // ── 6. Enemies (polymorphic render via Enemy*) ────────────
    // Enemy::render() is virtual; dispatches to each subclass.
    // Each enemy draws its character sprite + HP bar.
    for (Enemy* e : enemies)
        if (e->isAlive()) e->render(window);

    // ── 7. HUD + Tower panel ──────────────────────────────────
    renderHUD();
    renderTowerPanel();

    // ── 8. Between-wave prompt ────────────────────────────────
    if (!waveManager.isWaveActive() &&
        !waveManager.allWavesDone() &&
        state == State::PLAYING) {
        drawText("Press N to start next wave",
            8, ROWS * TILE - 22, 14, sf::Color(255, 220, 50));
    }

    // ── 9. PAUSED overlay ─────────────────────────────────────
    if (state == State::PAUSED) {
        sf::RectangleShape pauseOv(
            sf::Vector2f((float)(COLS * TILE), (float)(ROWS * TILE)));
        pauseOv.setFillColor(sf::Color(0, 0, 0, 130));
        window.draw(pauseOv);

        float cx = (COLS * TILE) / 2.f;
        float cy = (ROWS * TILE) / 2.f;
        drawText("PAUSED", cx - 72, cy - 26, 38, sf::Color(255, 255, 80));
        drawText("Press ESC to resume", cx - 110, cy + 28, 18);
    }
}


// ================================================================
//  RENDER HUD
//
//  The thin bar along the very top of the map area.
//  Displays:
//    - Coin sprite + gold count
//    - Heart sprite + lives count
//    - Wave counter (current / total)
//
//  makeSprite() is called for the coin and heart icons.
//  These sprites come from ui_coin.png and ui_heart.png loaded
//  by TextureManager::loadAll() at startup.
// ================================================================
void Game::renderHUD() {
    // Dark background strip
    sf::RectangleShape bar(sf::Vector2f((float)(COLS * TILE), 26.f));
    bar.setPosition(0.f, 0.f);
    bar.setFillColor(sf::Color(10, 10, 20, 210));
    window.draw(bar);

    // Coin icon (from assets/ui_coin.png) + gold value
    sf::Sprite coinSpr = makeSprite("ui_coin", 14.f, 13.f, 18.f);
    window.draw(coinSpr);
    drawText(std::to_string(gold), 26.f, 6.f, 14, sf::Color(255, 220, 60));

    // Heart icon (from assets/ui_heart.png) + lives value
    sf::Sprite heartSpr = makeSprite("ui_heart", 90.f, 13.f, 18.f);
    window.draw(heartSpr);
    drawText(std::to_string(lives), 102.f, 6.f, 14, sf::Color(255, 80, 80));

    // Wave counter text
    std::string waveStr = "Wave "
        + std::to_string(waveManager.getCurrentWave())
        + " / "
        + std::to_string(waveManager.getTotalWaves());
    drawText(waveStr, 160.f, 6.f, 14, sf::Color(180, 220, 255));
}


// ================================================================
//  RENDER TOWER PANEL
//
//  The right-hand panel (UI_WIDTH = 200px wide).
//  Contains:
//    - Section header
//    - 5 tower buttons (sprite thumbnail + name + cost)
//      Selected tower highlighted in gold; unaffordable greyed out
//    - Enemy legend (small sprite + name for each type)
//    - N / ESC reminder at the bottom
// ================================================================
void Game::renderTowerPanel() {
    float px = (float)(COLS * TILE);   // left edge of the panel

    // Panel background
    sf::RectangleShape panel(
        sf::Vector2f((float)UI_WIDTH, (float)(ROWS * TILE)));
    panel.setPosition(px, 0.f);
    panel.setFillColor(sf::Color(15, 15, 28));
    window.draw(panel);

    // Left separator line
    sf::RectangleShape sep(sf::Vector2f(2.f, (float)(ROWS * TILE)));
    sep.setPosition(px, 0.f);
    sep.setFillColor(sf::Color(60, 60, 90));
    window.draw(sep);

    // Header
    drawText("TOWERS", px + 55.f, 10.f, 16, sf::Color(255, 200, 50));
    drawText("[1-5] select", px + 28.f, 30.f, 11, sf::Color(160, 160, 180));
    drawText("Click to place", px + 22.f, 44.f, 11, sf::Color(160, 160, 180));

    // Tower data arrays — index matches selectedTowerType
    const char* names[] = { "1:Cannon","2:Sniper","3:MachineGun","4:Slow","5:Lightning" };
    const int   costs[] = { 100, 125, 80, 90, 150 };
    const char* keys[] = {
        "tower_cannon", "tower_sniper", "tower_machinegun",
        "tower_slow",   "tower_lightning"
    };

    // Draw one button per tower type
    for (int i = 0; i < 5; ++i) {
        float btnTop = 66.f + i * 58.f;
        bool  isSelected = (selectedTowerType == i && placingTower);
        bool  canAfford = (gold >= costs[i]);

        // Button background rectangle
        sf::RectangleShape btn(sf::Vector2f(182.f, 50.f));
        btn.setPosition(px + 8.f, btnTop);
        btn.setFillColor(isSelected ? sf::Color(50, 50, 75)
            : sf::Color(25, 25, 45));
        btn.setOutlineColor(
            isSelected ? sf::Color(255, 220, 60) :
            canAfford ? sf::Color(80, 80, 120) :
            sf::Color(50, 50, 60));
        btn.setOutlineThickness(isSelected ? 2.f : 1.f);
        window.draw(btn);

        // Tower sprite thumbnail (greyed out if unaffordable)
        // makeSprite() fetches the texture from TextureManager
        sf::Sprite thumb = makeSprite(keys[i], px + 28.f, btnTop + 25.f, 30.f);
        if (!canAfford) thumb.setColor(sf::Color(100, 100, 100, 180));
        window.draw(thumb);

        // Name and cost text
        sf::Color textCol = canAfford ? sf::Color::White : sf::Color(90, 90, 90);
        sf::Color costCol = canAfford ? sf::Color(200, 220, 80) : sf::Color(90, 90, 90);
        drawText(names[i], px + 52.f, btnTop + 8.f, 13, textCol);
        drawText(std::to_string(costs[i]) + "g", px + 52.f, btnTop + 28.f, 12, costCol);
    }

    // ── Enemy legend ──────────────────────────────────────────
    // Shows a small sprite + name for each enemy type so the
    // player knows what they're facing.
    float legendY = 362.f;
    drawText("-- Enemy Guide --", px + 20.f, legendY, 12, sf::Color(160, 160, 180));

    const char* enemyKeys[] = {
        "enemy_basic", "enemy_fast", "enemy_tank",
        "enemy_flying","enemy_splitter"
    };
    const char* enemyNames[] = { "Basic","Fast","Tank","Flying","Splitter" };

    for (int i = 0; i < 5; ++i) {
        float ey = legendY + 20.f + i * 26.f;
        // Small enemy sprite thumbnail
        sf::Sprite es = makeSprite(enemyKeys[i], px + 22.f, ey + 8.f, 20.f);
        window.draw(es);
        drawText(enemyNames[i], px + 36.f, ey, 12);
    }

    // Bottom reminders
    drawText("N   = next wave", px + 20.f, ROWS * TILE - 42.f, 12, sf::Color(255, 220, 50));
    drawText("ESC = pause", px + 28.f, ROWS * TILE - 24.f, 12, sf::Color(160, 160, 180));
}


// ================================================================
//  RENDER GAME OVER
//
//  Semi-transparent dark overlay drawn on top of the frozen game.
//  Shows a GAME OVER message and restart instructions.
// ================================================================
void Game::renderGameOver() {
    // Full-screen dark overlay
    sf::RectangleShape overlay(
        sf::Vector2f((float)(COLS * TILE + UI_WIDTH), (float)(ROWS * TILE)));
    overlay.setFillColor(sf::Color(0, 0, 0, 165));
    window.draw(overlay);

    float cx = (COLS * TILE) / 2.f;
    float cy = (ROWS * TILE) / 2.f;

    drawText("GAME OVER", cx - 130.f, cy - 55.f, 52, sf::Color(255, 50, 50));
    drawText("All lives lost!", cx - 88.f, cy + 16.f, 22, sf::Color(220, 220, 220));
    drawText("Press ENTER to restart", cx - 120.f, cy + 55.f, 18, sf::Color(180, 180, 180));
}


// ================================================================
//  RENDER WIN
//
//  Semi-transparent green overlay drawn on top of the frozen game.
//  Shows YOU WIN, final stats, and restart instructions.
// ================================================================
void Game::renderWin() {
    sf::RectangleShape overlay(
        sf::Vector2f((float)(COLS * TILE + UI_WIDTH), (float)(ROWS * TILE)));
    overlay.setFillColor(sf::Color(0, 0, 0, 155));
    window.draw(overlay);

    float cx = (COLS * TILE) / 2.f;
    float cy = (ROWS * TILE) / 2.f;

    drawText("YOU WIN!", cx - 112.f, cy - 55.f, 52, sf::Color(60, 255, 100));
    drawText("All waves cleared!", cx - 110.f, cy + 16.f, 22, sf::Color(220, 220, 220));

    // Final stats line
    std::ostringstream oss;
    oss << "Gold remaining: " << gold << "     Lives: " << lives;
    drawText(oss.str(), cx - 145.f, cy + 52.f, 18, sf::Color(255, 220, 50));
    drawText("Press ENTER to play again", cx - 138.f, cy + 85.f, 18, sf::Color(180, 180, 180));
}


// ================================================================
//  DRAW TEXT  (utility)
//
//  Creates an sf::Text each call, sets all properties, and draws.
//  Called by all render functions. The font was loaded in the
//  constructor; if it failed, text will still "draw" but be invisible.
// ================================================================
void Game::drawText(const std::string& str, float x, float y,
    unsigned charSize, sf::Color colour) {
    sf::Text text;
    text.setFont(font);
    text.setString(str);
    text.setCharacterSize(charSize);
    text.setFillColor(colour);
    text.setPosition(x, y);
    window.draw(text);
}
