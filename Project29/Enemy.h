#pragma once
#include "Entity.h"
#include "TextureManager.h"
#include <vector>
#include <SFML/Graphics.hpp>
using namespace std;

class Enemy : public Entity {
protected:
	float speed;
	float currentSpeed;
	int goldReward;
	int pathIndex;
	float progress;

	const vector<sf::Vector2f>* path; //Over here the pointer is shared and not owned
	string spriteKey;
	float spriteSize;

public:
	Enemy(float x, float y, int hp, float speed, int goldReward, const string& name,
		const string& spriteKey, float spriteSize, const vector<sf::Vector2f>* path);

	virtual ~Enemy() = default;

	//The following pure virtual function needs to be overriden in the inherited classes to showcase
	//each enemy's signature moving style
	virtual void move(float dt) = 0;

	//Colored circle + HP bar
	void render(sf::RenderWindow& window) override;

	//===Helpers===
	bool reachedEnd() const;
	float getProgress() const { return progress; }
	int getGoldReward() const { return goldReward; }
	float getSpeed() const { return speed; }
	float getCurrentSpeed() const { return currentSpeed; }
	void setCurrentSpeed(float s) { currentSpeed = s; }
	void resetSpeed() { currentSpeed = speed; }
	int getPathIndex() const { return pathIndex; }

protected:
	//This will help the enemy move along the path (Ironic)
	void followPath(float dt);

	//HP bar above the enemy circle
	void drawHpBar(sf::RenderWindow& window);
};

class BasicEnemy : public Enemy {
public:
	BasicEnemy(float x, float y, const vector<sf::Vector2f>* path);
	void move(float dt) override;
};

class FastEnemy : public Enemy {
public:
	FastEnemy(float x, float y, const vector<sf::Vector2f>* path);
	void move(float dt) override;
};

class TankEnemy : public Enemy {
public:
	TankEnemy(float x, float y, const vector<sf::Vector2f>* path);
	void move(float dt) override;
};

class FlyingEnemy : public Enemy {
private:
	sf::Vector2f destination;

public:
	FlyingEnemy(float x, float y, const vector<sf::Vector2f>* path);
	void move(float dt) override;
	void render(sf::RenderWindow& window) override; //custom shape
};

class SplitterEnemy : public Enemy {
private:
	bool splitTriggered;

public:
	SplitterEnemy(float x, float y, const vector<sf::Vector2f>* path);
	void move(float dt) override;
	void takeDamage(int dmg) override;
	bool shouldSplit() const { return splitTriggered; }
};