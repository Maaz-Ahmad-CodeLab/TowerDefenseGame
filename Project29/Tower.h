#pragma once
#include "Entity.h"
#include "Enemy.h"
#include "TextureManager.h"
#include <vector>
#include <memory>
#include <SFML/Graphics.hpp>

struct Projectile {
	float x, y, vx, vy;
	int damage;
	float speed;
	bool active;
	Enemy* target;
	string spriteKey;

	Projectile(float x, float y, Enemy* t, int dmg, float spd, const string& sprKey);
	void update(float dt);
	void render(sf::RenderWindow& window) const;
};

class Tower : public Entity {
protected:
	float range, fireRate, fireCooldown;
	int damage, cost, level;
	string spriteKey;
	string projKey;
	vector<Projectile> projectiles;

public:
	Tower(float x, float y, float range, int damage, float fireRate, int cost,
		const string& name, const string& spriteKey, const string& projKey);

	virtual ~Tower() = default;

	virtual void attack(vector<Enemy*>& enemies, float dt) = 0;
	void render(sf::RenderWindow& window) override;

	void updateProjectiles(float dt, vector<Enemy*>&);
	void renderProjectiles(sf::RenderWindow& window);

	bool inRange(Enemy* e) const;
	Enemy* findTarget(vector<Enemy*>& enemies) const;

	float getRange() const { return range; }
	int getDamage() const { return damage; }
	float getFireRate() const { return fireRate; }
	int getCost() const { return cost; }
	int getLevel() const { return level; }
	virtual void upgrade();

protected:
	void drawRangeCircle(sf::RenderWindow& window)const;
};

//These are the concrete tower types
class CannonTower : public Tower {
public:
	CannonTower(float x, float y);
	void attack(vector<Enemy*>& enemies, float dt) override;
};

class SniperTower : public Tower {
public:
	SniperTower(float x, float y);
	void attack(vector<Enemy*>& enemies, float dt) override;
};

class MachineGunTower : public Tower {
public:
	MachineGunTower(float x, float y);
	void attack(vector<Enemy*>& enemies, float dt) override;
};

class SlowTower : public Tower {
private:
	float slowFactor;
	float pulseTimer;

public:
	SlowTower(float x, float y);
	void attack(vector<Enemy*>& enemies, float dt) override;
	void render(sf::RenderWindow& window) override;  //custom: pulsing aura
};

class LightningTower : public Tower {
private:
	int chainCount;
	struct LightningBolt { 
		sf::Vector2f a, b; 
		float life; 
	};

	vector<LightningBolt> bolts;

public:
	LightningTower(float x, float y);
	void attack(vector<Enemy*>& enemies, float dt) override;
	void render(sf::RenderWindow& window) override; //custom: bolt lines
};