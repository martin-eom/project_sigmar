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

void Unit::Populate(std::map<std::string, SoldierInformation> classMap) {
	std::vector<std::vector<Soldier*>>* soldiers = &(this->soldiers);
	for(int i = 0; i < nrows; i++) {
		for(int j = 0; j < ncols; j++) {
			(*soldiers).at(i).at(j) = new Soldier(classMap.at(soldierType), this);
			liveSoldiers.push_back(this->soldiers.at(i).at(j));
			nLiveSoldiers++;
			if(this->soldiers.at(i).at(j)->ranged)
				this->soldiers.at(i).at(j)->ReloadTimer.unset();
		}
	}
};

void Unit::Place(Eigen::Vector2d pos, Eigen::Matrix2d rot) {
	std::vector<std::vector<Soldier*>>* soldiers = &(this->soldiers);
	std::vector<std::vector<Eigen::Vector2d>>* posInUnit = &(this->posInUnit);
	for(int i = 0; i < nrows; i++) {
		for(int j = 0; j < ncols; j++) {
			if(nSoldiers < maxSoldiers) {
				Soldier* soldier = (*soldiers)[i][j];
				soldier->pos = pos + rot * (*posInUnit)[i][j];
				soldier->posTarget = soldier->pos;
				soldier->rot = rot;
				soldier->angle = Angle(rot.coeff(0,1), rot.coeff(0,0));
				soldier->rotTarget = soldier->rot;
				soldier->angleTarget = Angle(rot.coeff(0,1),rot.coeff(0,0));
				soldier->vel << 0., 0.;
				soldier->speed = 0.;
				soldier->forwardSpeed = 0.;
				soldier->knockVel << 0., 0.;
				soldier->force << 0., 0.;
				nSoldiers++;
				soldier->placed = true;
				soldier->currentOrder = 0;
				soldier->arrived = false;
			}
		}
	}
	this->pos = pos;
	posTarget = this->pos;
	this->rot = rot;
	rotTarget = this->rot;
	vel << 0., 0.;
	placed = true;
	nSoldiersArrived = 0;
	nSoldiersOnFirstOrder = nSoldiers;
	std::cout  << "Unit placed with " << nLiveSoldiers << " live soldiers.\n";
}

void Unit::UpdatePos() {
	std::vector<std::vector<Soldier*>>* soldiers = &(this->soldiers);
	int nSoldiers = 0;
	Eigen::Vector2d pos;
	pos << 0., 0.;
	for(int i = 0; i < nrows; i++) {
		for(int j = 0; j < ncols; j++) {
			Soldier* soldier = (*soldiers)[i][j];
			if(soldier->placed && soldier->alive) {
				if(soldier->currentOrder == currentOrder) {
					pos += soldier->pos;
					nSoldiers++;
				}
			}
		}
	}
	// only stragglers are left: use their position instead of the map origin
	if(nSoldiers == 0) {
		for(auto soldier : liveSoldiers) {
			if(soldier->placed) {
				pos += soldier->pos;
				nSoldiers++;
			}
		}
	}
	if(nSoldiers > 0)
		pos /= nSoldiers;
	this->pos = pos;
}

void Unit::UpdateVel() {
	std::vector<std::vector<Soldier*>>* soldiers = &(this->soldiers);
	int nSoldiers = 0;
	Eigen::Vector2d vel;
	vel << 0., 0.;
	for(int i = 0; i < nrows; i++) {
		for(int j = 0; j < ncols; j++) {
			Soldier* soldier = (*soldiers)[i][j];
			if(soldier->placed && soldier->alive) {
				if(soldier->currentOrder == currentOrder) {
					vel += soldier->vel;
					nSoldiers++;
				}
			}
		}
	}
	if(nSoldiers > 0)
		vel /= nSoldiers;
	this->vel = vel;
}

void Unit::PosInUnitByID() {
	std::vector<std::vector<Eigen::Vector2d>>* posInUnit = &(this->posInUnit);
	double x0 = xspacing*(nrows - 1)/2.;
	double y0 = yspacing*(ncols - 1)/2.;
	for(int i = 0; i < nrows; i++) {
		for(int j = 0; j < ncols; j++) {
			(*posInUnit).at(i).at(j) << x0 - i*xspacing, y0 - j*yspacing;
		}
	}
}



void SoldierNextOrder(Soldier* soldier, Eigen::Vector2d posInUnit) {
	if(soldier->currentOrder == 0) {soldier->unit->nSoldiersOnFirstOrder--;}
	soldier->currentOrder++;
	soldier->arrived = false;
	Order* o = soldier->unit->orders.at(soldier->currentOrder).get();
	Order* po = soldier->unit->orders.at(soldier->currentOrder - 1).get();
	soldier->posTarget = o->pos + o->rot * posInUnit;
	soldier->rotTarget = o->rot;
	soldier->angleTarget = o->angleTarget;
	if(!o->target || (o->target != po->target)) {
		soldier->charging = true;
		soldier->chargeTimer.reset();
	}
}

Rrectangle SoldierRectangle(Soldier* soldier) {
	Unit* unit = soldier->unit;
	Order* o = unit->orders.at(soldier->currentOrder).get();
	switch(o->type) {
	case ORDER_ATTACK:
		unit = dynamic_cast<AttackOrder*>(o)->target;
		break;
	case ORDER_TARGET:
		unit = dynamic_cast<TargetOrder*>(o)->target;
		break;
	}
	double halfWidth, halfDepth;
	halfWidth = (unit->ncols - 1) * unit->yspacing * 0.5 + 1.*soldier->rad;
	halfDepth = (unit->nrows - 1) * unit->xspacing * 0.5 + 1.*soldier->rad;
	Eigen::Vector2d pos;
	Eigen::Matrix2d rot;
	//if(o->type == ORDER_MOVE || true) {
	//	MoveOrder* mo = dynamic_cast<MoveOrder*>(o);
		pos = o->pos;
		rot = o->rot;
	//}
	return Rrectangle(halfWidth, halfDepth, pos, rot);
}

Rrectangle UnitRectangle(Unit* unit, int orderID) {
	Order* o = unit->orders.at(orderID).get();
	switch(o->type) {
	case ORDER_ATTACK:
		unit = dynamic_cast<AttackOrder*>(o)->target;
		break;
	case ORDER_TARGET:
		unit = dynamic_cast<TargetOrder*>(o)->target;
		break;
	}
	double halfWidth, halfDepth;
	if(unit->maxSoldiers == 1) {
		halfWidth = halfDepth = unit->soldiers.at(0).at(0)->rad;
	}
	else {
		halfWidth = (unit->ncols - 1) * unit->yspacing * 0.5;
		halfDepth = (unit->nrows - 1) * unit->xspacing * 0.5;
	}
	Eigen::Vector2d pos;
	Eigen::Matrix2d rot;
	//if(o->type == ORDER_MOVE) {
		//MoveOrder* mo = dynamic_cast<MoveOrder*>(o);
		pos = o->pos;
		rot = o->rot;
	//}
	return Rrectangle(halfWidth, halfDepth, pos, rot);
}

Rrectangle OnSpotUnitRectangle(Unit* unit) {
	double halfWidth, halfDepth;
	if(unit->maxSoldiers == 1)
		halfWidth = halfDepth = unit->soldiers.at(0).at(0)->rad;
	else {
		halfWidth = (unit->ncols - 1) * unit->yspacing * 0.5;
		halfDepth = (unit->nrows - 1) * unit->xspacing * 0.5;
	}
	return Rrectangle(halfWidth, halfDepth, unit->pos, unit->rot);
};

Rrectangle UnitRectangle(Unit* unit, int orderID, const std::vector<OrderPtr>& orders) {
	double halfWidth, halfDepth;
	if(unit->maxSoldiers == 1)
		halfWidth = halfDepth = unit->soldiers.at(0).at(0)->rad;
	else {
		halfWidth = (unit->ncols - 1) * unit->yspacing * 0.5;
		halfDepth = (unit->nrows - 1) * unit->xspacing * 0.5;
	}
	Order* o = orders.at(orderID).get();
	Eigen::Vector2d pos;
	Eigen::Matrix2d rot;
	if(o->type == ORDER_MOVE) {
		MoveOrder* mo = dynamic_cast<MoveOrder*>(o);
		pos = mo->pos;
		rot = mo->rot;
	}
	else {
		pos = o->pos;
		rot = o->rot;
	}
	return Rrectangle(halfWidth, halfDepth, pos, rot);
}

// Half of the longer side of the formation, up to the outer edge of the soldiers
double UnitRadius(Unit* unit) {
	double halfWidth = (unit->ncols - 1) * unit->yspacing * 0.5;
	double halfDepth = (unit->nrows - 1) * unit->xspacing * 0.5;
	return std::max(halfWidth, halfDepth) + unit->soldiers.at(0).at(0)->rad;
}

struct UnitDistance {
	Unit* unit;
	double dist;

	UnitDistance(Unit* me, Unit* them) {
		unit = them;
		dist = (me->pos - them->pos).norm();
	}
};

bool compareUnitDistance(const UnitDistance &a, const UnitDistance &b) {
	return a.dist < b.dist;
}

#endif