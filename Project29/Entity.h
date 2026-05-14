#pragma once
#include <SFML/Graphics.hpp>
#include <string>
using namespace std;

class Entity {
protected:
	float x, y;
	int hp, maxHp;
	bool alive;
	string name;

public:
	Entity(float x, float y, int hp, const string& name) : x(x), y(y),
		hp(hp), maxHp(hp), alive(true), name(name){ }

	virtual ~Entity() = default;

	// =====Pure Virtual Interface=====
	virtual void render(sf::RenderWindow& window) = 0;
	virtual void takeDamage(int dmg);

	//======Getters=======
	float getX()const {
		return x;
	}

	float getY()const {
		return y;
	}

	int getHp()const {
		return hp;
	}

	int getMaxHp()const {
		return maxHp;
	}

	bool isAlive()const {
		return alive;
	}

	string getName()const {
		return name;
	}

	//=====Setters=====
	void setPosition(float nx, float ny) {
		x = nx;
		y = ny;
	}

	void setAlive(bool a) {
		alive = a;
	}

	//=====Operator Overloading=====
	bool operator < (const Entity& other)const {
		return hp < other.hp;
	}

	bool operator == (const Entity& other)const {
		return hp == other.hp;
	}
};

