#ifndef ORDER_RULES
#define ORDER_RULES

//#include <orders.h>
#include <pathfinding.h>
#include <model.h>

bool orderInDeploymentZone(Eigen::Vector2d pos, Model* model, Unit* unit);

// Whether a player may end their turn with these orders. orderList has one entry for each of the player's units.
bool ordersAllowed(Model* model, Player* player, const std::vector<std::vector<OrderPtr>>& orderList);
bool orderInMapBoundaries(Eigen::Vector2d pos, Map* map);
bool orderCollidesWithMapObjects(Eigen::Vector2d pos, Eigen::Matrix2d rot, Map* map, Unit* unit);
bool canShootTarget(Unit* unit, Unit* target, Map* map);
Unit* canShootSomethingFromOrder(Eigen::Vector2d pos, Unit* unit, Player* player, Map* map);

#endif