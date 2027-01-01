#include <units.h>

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

double UnitRadius(Unit* unit) {
	double halfWidth = (unit->ncols - 1) * unit->yspacing * 0.5;
	double halfDepth = (unit->nrows - 1) * unit->xspacing * 0.5;
	return std::max(halfWidth, halfDepth) + unit->soldiers.at(0).at(0)->rad;
}

bool compareUnitDistance(const UnitDistance &a, const UnitDistance &b) {
	return a.dist < b.dist;
}
