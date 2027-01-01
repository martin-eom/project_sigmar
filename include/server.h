#ifndef SERVER
#define SERVER

#include <base.h>
#include <units.h>
#include <map.h>
#include <model.h>
//#include <player.h>

#include <cstdio>

class Game : public Listener {
	public:
		Game(EventManager* em) : Listener(em) {};
	private:
		void Notify(Event* ev) {};
};

#endif