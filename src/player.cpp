#include <player.h>
#include <units.h>

Player::~Player() {
	for(auto unit : units) {
		delete unit;
	}
	units.clear();
}
