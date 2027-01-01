#ifndef UNITS
#define UNITS

#include <soldiers.h>
#include <orders.h>
#include <player.h>
#include <timer.h>
#include <rng.h>
#include <extra_math.h>

#include <iostream>
#include <vector>
#include <cstdlib>
#include <map>

class Map;

class Unit {
public:
	// loaded stats
	std::string tag;
	int maxSoldiers = 1;
	int ncols = 1;
	int nrows = 1;
	double xspacing = 0.;
	double yspacing = 0.;
	std::string soldierType;
	bool ranged = false;
	bool primaryRanged = false;
	double range = 0.;
	double rangedAngle = 0.;
	// generated members
	Player* player;
	int model_index;
	std::vector<std::vector<Soldier*>> soldiers;//{_nrows, std::vector<Soldier*>(_width, NULL)};
	std::vector<Soldier*> liveSoldiers;
	std::vector<std::vector<Eigen::Vector2d>> posInUnit;;//{_nrows, std::vector<Eigen::Vector2d>(_width, Eigen::Vector2d())};
	int nSoldiers;
	int nLiveSoldiers;
	int currentOrder;
	int nSoldiersArrived;
	int nSoldiersOnFirstOrder = 0;
	bool placed;
	Eigen::Vector2d pos = Eigen::Vector2d::Zero();
	Eigen::Vector2d posTarget;
	Eigen::Matrix2d rot;
	Eigen::Matrix2d rotTarget;
	std::vector<OrderPtr> orders;
	Eigen::Vector2d vel;
	bool enemyContact;
	Timer targetUpdateTimer = Timer(RNG::uniformInt(100, 119));
	Timer rangedTargetUpdateTimer = Timer(RNG::uniformInt(120, 139));
	Unit* rangedTarget = NULL;
	//std::vector<Unit*> targetedBy;
	
	void Populate(std::map<std::string, SoldierInformation> classMap);
	void Place(Eigen::Vector2d pos, Eigen::Matrix2d rot);
	void MoveTarget();
	void UpdatePos();
	void UpdateVel();
	void PosInUnitByID();

	void NextOrder(Map* map);
	void DeleteObsoleteOrder();
	void PostCombatFormup();
	void NextOrderPathfinding(Order* oldOrder, Order* newOrder, Map* map);
	bool CurrentOrderCompleted();
	void AdvanceOrder(Map* map);
	void UpdateTargetPath(Map* map, EventManager* em);
	bool CheckIfTargetHasRunAway();
	void ResetCharging();
	void SoldierMovement(Map* map, double* dt);//, double* time1 = NULL, double* time2 = NULL, double* time3 = NULL, double* time4 = NULL, double* timePass1 = NULL, double* timePass2 = NULL, double* timePass3 = NULL);
	void StripTransitionOrders();
	void RenewOrders(EventManager* em);
	void Reform();

	bool UseOrderTarget(Map* map);
	void FindRangedTarget(std::vector<Player*> players);

	void init(std::map<std::string, SoldierInformation> classMap) {
		soldiers = std::vector<std::vector<Soldier*>>(nrows, std::vector<Soldier*>(ncols, NULL));
		posInUnit = std::vector<std::vector<Eigen::Vector2d>>(nrows, std::vector<Eigen::Vector2d>(ncols, Eigen::Vector2d()));
		nLiveSoldiers = 0;
		Populate(classMap);
		PosInUnitByID();
		enemyContact = false;
	}

	Unit(UnitInformation info, Player* player, std::map<std::string, SoldierInformation> classMap) {
		tag = info.tag;
		soldierType = info.soldier_type;
		maxSoldiers = info.formation_max_soldiers;
		ncols = info.formation_columns;
		nrows = info.formation_rows;
		xspacing = info.formation_x_spacing;
		yspacing = info.formation_y_spacing;

		ranged = info.ranged_ranged;
		range = info.ranged_range;
		rangedAngle = info.ranged_angle;
		primaryRanged = info.primary_ranged;

		this->player = player;

		nSoldiers = 0;
		placed = false;

		init(classMap);

	}

	~Unit();	// defined in unit_functions.h
};

struct UnitSorter {
	inline bool operator() (const Unit* unit1, const Unit* unit2) {
		return (unit1->nLiveSoldiers < unit2->nLiveSoldiers);
	}
};

void SoldierNextOrder(Soldier* soldier, Eigen::Vector2d posInUnit);
Rrectangle SoldierRectangle(Soldier* soldier);
Rrectangle UnitRectangle(Unit* unit, int orderID);
Rrectangle OnSpotUnitRectangle(Unit* unit);
Rrectangle UnitRectangle(Unit* unit, int orderID, const std::vector<OrderPtr>& orders);

// Half of the longer side of the formation, up to the outer edge of the soldiers
double UnitRadius(Unit* unit);

struct UnitDistance {
	Unit* unit;
	double dist;

	UnitDistance(Unit* me, Unit* them) {
		unit = them;
		dist = (me->pos - them->pos).norm();
	}
};

bool compareUnitDistance(const UnitDistance &a, const UnitDistance &b);

#endif