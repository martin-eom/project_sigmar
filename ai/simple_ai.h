#ifndef SIMPLE_AI
#define SIMPLE_AI

#include <random>
#include <algorithm>
#include <memory>

#include <base.h>
#include <model.h>
#include <order_rules.h>
#include <rng.h>
#include <extra_math.h>


struct TargetContainer {
	Unit* target;
	double distance;

	TargetContainer(Unit* target, double distance) {
		this->target = target;
		this->distance = distance;
	}

	bool operator < (const TargetContainer& cont) const {
		return (distance < cont.distance);
	}
};


class SimpleAI : public Listener{
public:
	Player* player;
	Model* model;
	bool gameStarted = false;
	std::vector<std::vector<OrderPtr>> orderList;
	std::vector<Unit*> targets;

	// the player has to have their units already
	SimpleAI(Player* player, Model* model, EventManager* em) : Listener(em) {
		this->player = player;
		this->model = model;
		targets.resize(player->units.size(), NULL);
	}

	void GiveOrders();
	Player* Opponent();
	
	void GivePlaceOrder(Unit* unit, std::vector<OrderPtr>* orders);
	void ValidateOldTarget(int unitNum);
	void FindNewTarget(Unit* unit, int unitNum);
	void GiveOrderToTarget(Unit* unit, int unitNum, std::vector<OrderPtr>* orders);

private:
	void Notify(Event* ev) {
		switch(ev->type) {
		case GAME_PAUSED_EVENT:
			if(model->currentPlayer == player)
				GiveOrders();
			break;
		}
	}
};

// Creates an AI for each player that the settings give to one. Call it after the army lists are loaded.
// The caller keeps them: without them, the game waits forever for the orders of these players.
// They have to be gone before the model and the event manager are deleted.
[[nodiscard]] std::vector<std::unique_ptr<SimpleAI>> CreateSimpleAIs(Model* model);

#endif