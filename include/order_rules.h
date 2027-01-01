#ifndef ORDER_RULES
#define ORDER_RULES

//#include <orders.h>
#include <pathfinding.h>
#include <model.h>

bool orderInDeploymentZone(Eigen::Vector2d pos, Model* model, Unit* unit) {
	Point orderPos(pos);
	for(auto dz : model->map->deploymentZones) {
		if(dz->player_id == 
			std::find(model->players.begin(), model->players.end(), unit->player)
			- model->players.begin())
			if(PointPolygonCollision(&orderPos, dz)) {
				return true;
			}
	}
	return false;
}

// Whether a player may end their turn with these orders. orderList has one entry for each of the player's units.
bool ordersAllowed(Model* model, Player* player, const std::vector<std::vector<OrderPtr>>& orderList) {
	if(model->state != MODEL_GAME_PAUSED && model->state != MODEL_GAME_READY_TO_START) return false;
	if(!player || player != model->currentPlayer) return false;
	if(orderList.size() != player->units.size()) return false;
	for(int i = 0; i < orderList.size(); i++) {
		Unit* unit = player->units.at(i);
		const std::vector<OrderPtr>& orders = orderList.at(i);
		for(const auto& o : orders) {
			if(!o) return false;
			// the target may be dead: old orders can be sent again
			if((o->type == ORDER_ATTACK || o->type == ORDER_TARGET || o->_combat) && (!o->target || o->target->player == player)) return false;
		}
		// units that aren't deployed yet have to start with a move order into the player's deployment zone
		if(!unit->placed) {
			if(orders.empty() || orders.at(0)->type != ORDER_MOVE) return false;
			if(!orderInDeploymentZone(orders.at(0)->pos, model, unit)) return false;
		}
	}
	return true;
}

bool orderInMapBoundaries(Eigen::Vector2d pos, Map* map) {
	return 0 < pos.x() && pos.x() < map->width && 0 < pos.y() && pos.y() < map->height;
}

bool orderCollidesWithMapObjects(Eigen::Vector2d pos, Eigen::Matrix2d rot, Map* map, Unit* unit) {
	double halfWidth, halfDepth;
	halfWidth = (unit->ncols - 1) * unit->yspacing * 0.5 + 1.*unit->soldiers.at(0).at(0)->rad;
	halfDepth = (unit->nrows - 1) * unit->xspacing * 0.5 + 1.*unit->soldiers.at(0).at(0)->rad;

	Rrectangle orderRectangle(halfWidth, halfDepth, pos, rot);
	for(auto object : map->mapObjects) {
		switch(object->type) {
		case MAP_RECTANGLE:
		case MAP_TRIANGLE:
		case MAP_BORDER:
			if(PolygonPolygonCollision(&orderRectangle, dynamic_cast<Ppolygon*>(object))) return true;
			break;
		case MAP_CIRCLE:
			if(CirclePolygonCollision(dynamic_cast<Circle*>(object), &orderRectangle)) return true;
			break;
		}
	}
	return false;
}

bool canShootTarget(Unit* unit, Unit* target, Map* map) {
	double unitRad = UnitRadius(unit);
	Circle cUnit(unit->pos, unitRad);
	Circle cTarget(target->pos, unitRad);
	return target->nLiveSoldiers > 0 && (target->pos - unit->pos).norm() < unit->range && FreePath(&cUnit, &cTarget, map, true);
}

Unit* canShootSomethingFromOrder(Eigen::Vector2d pos, Unit* unit, Player* player, Map* map) {
	for(auto target : player->units) {
		if(canShootTarget(unit, target, map))
			return target;
	}
	return NULL;
}

#endif