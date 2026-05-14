#include "Enemy.h"
#include "TextureManager.h"
#include <cmath>
#include <algorithm>
using namespace std;

//================================================================
//Enemy - Abstract Base Class Implementation

//This file implements:
//   1. The shared Enemy constructor
//   2. followPath() - movement logic shared by all ground enemies
//   3. reachedEnd() - checks if an enemy has exited the map
//   4. drawHpBar() - draws the green/red HP bar above every enemy
//   5. render() - draws the sprite + HP bar (shared by all enemies)

//Then each concrete subclass gets its own constructor and move().
//move() is the ONLY function that differs meaningfully per enemy type.
//Everything else (render, HP bar, path following) is inherited
//================================================================

//----------------------------------------------------------------
//Enemy Constructor

//Called by every subclass constructor via the initializer list
//Parameters:
//  x, y          -starting position in pixels (first path waypoint)
//  hp            -maximum and starting health points
//  speed         -base movement speed in pixels per second
//  goldReward    -gold the prayer earns when this enemy dies
//  name          -string identifier e.g "BasicEnemy"
//  spriteKey     -key into TextureManager e.g "enemy_basic"
//  spriteSize    -how large to draw the sprite (pixels, square)
//  path          -pointer to the shared list of waypoint positions
//----------------------------------------------------------------

Enemy::Enemy(float x, float y, int hp, float speed, int goldReward, const string& name,
	const string& spriteKey, float spriteSize, const vector<sf::Vector2f>* path) :
	Entity(x, y, hp, name), 
	speed(speed), 
	currentSpeed(speed), 
	goldReward(goldReward),
	pathIndex(1),
	progress(0.f),
	path(path),
	spriteKey(spriteKey),
	spriteSize(spriteSize){ }

//-------------------------------------------------------------------
//followPath

//Moves this enemy one step along the waypoint list each frame.
//Called from move() in BasicEnemy, FastEnemy, TankEnemy,
//and SplitterEnemy. FlyingEnemy does NOT call this - it flies
//in a straight line instead.

//How it works:
//  -Look at next waypoint (pathPoints[pathIndex])
//  -Calculate direction and distance to it
//  -Move (currentSpeed*dt) pixels toward it this frame
//  -If we overshoot, snap to the waypoint and advance pathIndex
//---------------------------------------------------------------

void Enemy::followPath(float dt) {
	//Safety check: do nothing if path is null or we are past the end
	if (!path || pathIndex >= (int)path->size()) return;

	sf::Vector2f target = (*path)[pathIndex];

	//Vector from current position to the target waypoint
	float dx = target.x - x;
	float dy = target.y - y;
	float dist = sqrt(dx * dx + dy * dy);

	//How far we move this frame(pixels)
	float step = currentSpeed * dt;

	if (step >= dist) {
		//We would overshoot - snap exactly to the waypoint instead
		x = target.x;
		y = target.y;
		pathIndex++;
	}
	else {
		//Move step pixels in the direction of the target
		x -= (dx / dist) * step;
		y -= (dy / dist) * step;
	}

	//progress ranges from 0.0 at spawn to 1.0 at exit
	//Towers use this to prioritize the enemy closest to escaping
	progress = (float)pathIndex / (float)path->size();
}

//---------------------------------------------------------
//reachedEnd

//Returns true when the enemy has walked past the final waypoint.
//Game::update() checks this every frame; if true it deducts a
//life and marks the enemy as dead so it is removed.
//---------------------------------------------------------

bool Enemy::reachedEnd() const {
	return path && pathIndex >= (int)path->size();
}

//---------------------------------------------------------
//drawHpBar

//Draws a small health bar directly above the enemy sprite.
//The bar is green when full and transitions to red as HP drops

//Three rectangles drawn in order:
//  1.Dark red background (full width - represents max HP)
//  2.Colored foreground  (scaled to hp/maxHP - represents curretn HP)
//  3.Thin dark border    (around the background for readability)
//---------------------------------------------------------

void Enemy::drawHpBar(sf::RenderWindow& window) {
	//Bar dimensions - slightly wider than the sprite itself
	float barW = spriteSize * 1.1f;
	float barH = 5.f;

	//Fraction of HP remaining (1.0 = full health, 0.0 = dead)
	float frac = (float)hp / (float)maxHp;

	//Position: centered horizontally above the sprite
	float bx = x - barW / 2.f;
	float by = y - spriteSize / 2.f - 9.f;

	//1. Dark red background (shows how much HPhas been lost
	sf::RectangleShape bg(sf::Vector2f(barW, barH));
	bg.setPosition(bx, by);
	bg.setFillColor(sf::Color(100, 0, 0, 200));
	window.draw(bg);

	//2. Coloured foreground - green when healthy, red when low
	sf::RectangleShape fg(sf::Vector2f(barW * frac, barH));
	fg.setPosition(bx, by);
	sf::Uint8 red = (sf::Uint8)(255 * (1.5 - frac)); //increases as HP falls
	sf::Uint8 green = (sf::Uint8)(255 * frac);       //decreases as HP falls
	fg.setFillColor(sf::Color(red, green, 0, 230));
	window.draw(fg);

	//3. Thin dark border around the full bar for clarity
	sf::RectangleShape border(sf::Vector2f(barW, barH));
	border.setPosition(bx, by);
	border.setFillColor(sf::Color::Transparent);
	border.setOutlineColor(sf::Color(20, 20, 20, 180));
	border.setOutlineThickness(1.f);
	window.draw(border);
}

//--------------------------------------------------------------
//Render  (shared by all enemy types)

//Steps:
//1. Call makeSprite() from TextureManager.h
//   -> looks up the sf::Texture by spriteKey
//   -> creates a scaled, centred sf::Sprite  at (x, y)
//2. Draw the sprite to the window
//3. Draw theHP bar above it

//This is a virtual function. If a subclass needed completely
//different visuals it could override this. Currently all five
//enemy types share this same render - only their sprite image
//and size differ, which is handled by spriteKey and spriteSize
//---------------------------------------------------------------

void Enemy::render(sf::RenderWindow& window) {
	//makeSprite() is a free function declared in TextureManager.h
	//It fetches the texture, scales it to spriteSize, centres it on (x, y)
	sf::Sprite spr = makeSprite(spriteKey, x, y, spriteSize);
	window.draw(spr);

	//Draw the HP bar floating above the sprite
	drawHpBar(window);
}

// ================================================================
//  Concrete enemy subclass implementations

//  Each subclass only needs two things:
//    1. A constructor that passes its specific stats up to Enemy()
//    2. A move() implementation

//  Stats at a glance:
//    Type          HP    Speed  Gold  SpriteSize
//    BasicEnemy    100   80     10    28
//    FastEnemy      40  160     15    24
//    TankEnemy     500   35     40    36
//    FlyingEnemy    70  110     20    28
//    SplitterEnemy 150   65     25    28
// ================================================================

// ----------------------------------------------------------------
//  BasicEnemy

//  The standard enemy type. Average HP and speed.
//  Appears from Wave 1 onward so the player can learn the path.
//  No special ability — purely a normal ground unit.
// ----------------------------------------------------------------
BasicEnemy::BasicEnemy(float x, float y, const vector<sf::Vector2f>* path) :
	Enemy(x, y,
		100,               //HP
		80.f,              //speed in pixels/sec
		10,                //gold reward on death
		"BasicEnemy",      //name string
		"enemy_basic",     //sprite kwy -> TextureManager looks up assets/enemy_basic.png
		28.f,              //rendered sprite size in pixels
		path){ }           //pointer to the shared path

//move() simply walks along the path - no special behaviour
void BasicEnemy::move(float dt) {
	followPath(dt);
}

//-----------------------------------------------------------------
//  FastEnemy

//  Twice as fast as BasicEnemy but with very low HP.
//  Introduced in Wave 2.

//  Danger: reaches the exit before slow-firing towers can react.
//  Counter: MachineGunTower (high fire rate) or SlowTower.
// ----------------------------------------------------------------
FastEnemy::FastEnemy(float x, float y, const vector<sf::Vector2f>* path):
	Enemy(x, y,
		40,
		160.f,
		15,
		"FastEnemy",
		"enemy_fast",
		24.f,
		path){ }

void FastEnemy::move(float dt) {
	followPath(dt);
}

// ----------------------------------------------------------------
//  TankEnemy

//  Extremely high HP, very slow movement.
//  Introduced in Wave 3.

//  Danger: soaks enormous amounts of damage; cheap towers cannot
//  kill it before it walks to the exit.
//  Counter: CannonTower deals high damage per shot.
//  Visual note: spriteSize 36 makes it visibly larger than others.
// ----------------------------------------------------------------
TankEnemy::TankEnemy(float x, float y, const vector<sf::Vector2f>* path):
	Enemy(x, y,
		500,
		35.f,
		40,
		"TankEnemy",
		"enemy_tank",
		36.f,
		path){ }

void TankEnemy::move(float dt) {
	followPath(dt);
}

// ----------------------------------------------------------------
//  FlyingEnemy

//  Ignores the ground path entirely. Flies in a straight line
//  from the spawn point directly to the exit tile.
//  Introduced in Wave 3.

//  Danger: bypasses towers placed specifically to cover path bends.
//  Counter: SniperTower has range long enough to cover the diagonal.

//  move() does NOT call followPath().
//  Instead it calculates a direct vector to 'destination' (exit)
//  and moves along it every frame.
// ----------------------------------------------------------------
FlyingEnemy::FlyingEnemy(float x, float y, const vector<sf::Vector2f>* enemies) :
	Enemy(x, y,
		70,
		110.f,
		20,
		"FlyingEnemy",
		"enemy_flying",
		28.f,
		path) {
	//Cache the exit position (last waypoint) so move() can aim straight for it
	destination = path->back();
}

void FlyingEnemy::move(float dt) {
	//Direction vector from current position straight to the exit
	float dx = destination.x - x;
	float dy = destination.y - y;
	float dist = sqrt(dx * dx + dy * dy);

	//Within 2 pixels of the exit - treat as arrived
	if (dist < 2.f) {
		//Setting pathIndex to path->size() makes reachedEnd() return true
		//which causes Game::update() to deduct a life
		pathIndex = (int)path->size();
		return;
	}

	//Move in a straight line toward exit
	float step = currentSpeed * dt;
	x += (dx / dist) * step;
	y += (dy / dist) * step;

	// Approximate progress for tower targeting priority
	// Uses distance remaining / rough map diagonal as an estimate
	progress = 1.f - (dist / 900.f);
	if (progress < 0.f) progress = 0.f;
}

// ----------------------------------------------------------------
//  SplitterEnemy   (custom enemy type — OOP requirement)

//  A medium-strength enemy with a unique death ability:
//  when it dies, it splits into TWO BasicEnemies at the same
//  path position. This is handled in Game::handleSplits() which
//  checks shouldSplit() on every dead enemy each frame.

//  Introduced in Wave 4.

//  Danger: killing it carelessly (e.g. near the exit with no
//  towers nearby) spawns two new threats.
//  Counter: kill it early while plenty of towers can handle the children.

//  takeDamage() is overridden because the base Entity::takeDamage()
//  sets alive=false but does not set our splitTriggered flag.
//  We must intercept the death here to raise that flag.
// ----------------------------------------------------------------
SplitterEnemy::SplitterEnemy(float x, float y,
	const std::vector<sf::Vector2f>* path)
	: Enemy(x, y,
		150,                // HP
		65.f,               // speed
		25,                 // gold reward
		"SplitterEnemy",
		"enemy_splitter",   // assets/enemy_splitter.png
		28.f,
		path),
	splitTriggered(false)     // flag starts false; set to true only on death
{}

void SplitterEnemy::move(float dt) {
	// Same ground path following as BasicEnemy
	followPath(dt);
}

// Override takeDamage to intercept death and raise the split flag.
// Game::handleSplits() reads shouldSplit() and spawns two
// BasicEnemies at getPathIndex() if it returns true.
void SplitterEnemy::takeDamage(int dmg) {
	hp -= dmg;

	if (hp <= 0) {
		hp = 0;
		alive = false;   // marks this enemy for removal
		splitTriggered = true;    // tells Game to spawn two BasicEnemies here
	}
	// If still alive, no special behaviour — just take the damage
}