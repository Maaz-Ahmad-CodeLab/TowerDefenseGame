#include "Entity.h"

//takeDamage is shared by ALL entities
void Entity::takeDamage(int dmg) {
	hp -= dmg;
	if (hp <= 0) {
		hp = 0;
		alive = false;
	}
}