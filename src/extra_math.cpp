#include <extra_math.h>

double Angle(double sin, double cos) {
	if(sin > 0) {
		return acos(cos);
	}
	else {
		return -acos(cos);
	}
}

double Tans(double sin, double cos) {
	return sin / cos;
}

Eigen::Matrix2d Rotation(double angle) {
	double _cos = cos(angle);
	double _sin = sin(angle);
	Eigen::Matrix2d rot; rot << _cos, -_sin, _sin, _cos;
	return rot;
}

Eigen::Vector2d StraightIntersect(Straight l1, Straight l2) {
	//only works if intersect exists
	Eigen::Vector2d intersect;
	double x,y;
	if(l1.vertical) {
		x = l1.vertical_x;
		y = l2.a*x + l2.b;
	}
	else if(l2.vertical) {
		x = l2.vertical_x;
		y = l1.a*x + l1.b;
	}
	else {
		x = (l2.b - l1.b) / (l1.a - l2.a);
		y = l1.a*x + l1.b;
	}
	intersect << x, y;
	return intersect;
}

Rrectangle::Rrectangle(double hl, double hw, Eigen::Vector2d pos, Eigen::Matrix2d rot) : Ppolygon(pos, rot) {
	// a negative size would reverse the order of the corners
	hl = std::abs(hl);
	hw = std::abs(hw);
	this->hl = hl;
	this->hw = hw;
	this->hdiag = pow(hw*hw + hl*hl, 0.5);
	Eigen::Vector2d cornerPos;
	corners.reserve(4);
	cornerPos << -hw, hl; cornerPos = rot*cornerPos + pos;
	corners.push_back(Corner(cornerPos));
	cornerPos << hw, hl; cornerPos = rot*cornerPos + pos;
	corners.push_back(Corner(cornerPos));
	cornerPos << hw, -hl; cornerPos = rot*cornerPos + pos;
	corners.push_back(Corner(cornerPos));
	cornerPos << -hw, -hl; cornerPos = rot*cornerPos + pos;
	corners.push_back(Corner(cornerPos));
}

void Ppolygon::Reposition(Eigen::Vector2d pos) {
	Eigen::Vector2d dist = pos - this->pos;
	for(auto& corner : corners) {
		corner.pos += dist;
	}
	this->pos += dist;
}

void Ppolygon::Rotate(Eigen::Matrix2d rot) {
	Eigen::Matrix2d rotDiff = rot * this->rot.transpose();
	for(auto& corner : corners) {
		corner.pos = rotDiff * (corner.pos - pos) + pos;
	}
	this->rot = rot;
}

void Rrectangle::Reshape(double hl, double hw) {
	hl = std::abs(hl);
	hw = std::abs(hw);
	Eigen::Vector2d cornerPos;
	cornerPos << -hw, hl; cornerPos = rot*cornerPos + pos;
	corners.at(0).pos = cornerPos;
	cornerPos << hw, hl; cornerPos = rot*cornerPos + pos;
	corners.at(1).pos = cornerPos;
	cornerPos << hw, -hl; cornerPos = rot*cornerPos + pos;
	corners.at(2).pos = cornerPos;
	cornerPos << -hw, -hl; cornerPos = rot*cornerPos + pos;
	corners.at(3).pos = cornerPos;
	this->hl = hl;
	this->hw = hw;
}

bool LineCircleCollision(Point* l1, Point* l2, Circle* circ) {
	Eigen::Matrix2d rot;
	Eigen::Vector2d l = l2->pos - l1->pos;
	Eigen::Vector2d lc = circ->pos - l1->pos;
	double L = l.norm();
	double sin = l.coeff(1) / L;
	double cos = l.coeff(0) / L;
	rot << cos, -sin, sin, cos;
	Eigen::Vector2d lcrot = rot.transpose()*lc;
	if(0 < lcrot.coeff(0) && lcrot.coeff(0) < L)
		return abs(lcrot.coeff(1)) < circ->rad;
	else {
		return lc.norm() < circ->rad || (circ->pos - l2->pos).norm() < circ->rad;
	}
}

bool PointBelowLine(Point* p, Point* l1, Point* l2) {	// checks the direction of the cross product (l2-l1) x (p-l1)
	double Sine = (l2->pos.coeff(0) - l1->pos.coeff(0))*(p->pos.coeff(1) - l1->pos.coeff(1))
		- (l2->pos.coeff(1) - l1->pos.coeff(1))*(p->pos.coeff(0) - l1->pos.coeff(0));
	return Sine < 0;
}

bool PointPolygonCollision(Point* p, Ppolygon* pol) {
	for(int nCorner = 0; nCorner < pol->corners.size(); nCorner++) {
		if(!PointBelowLine(p, &pol->corners.at(nCorner), &pol->corners.at((nCorner+1)%pol->corners.size())))
			return false;
	}
	return true;
}

bool PointRectangleCollision(Point* p, Rrectangle* rec) {
	return PointPolygonCollision(p, rec);
	/*Eigen::Vector2d rotPos = rec->rot.transpose() * (p->pos - rec->pos);
	return -rec->hw <= rotPos.coeff(0) && rotPos.coeff(0) <= rec->hw 
		&& -rec->hl <= rotPos.coeff(1) && rotPos.coeff(1) <= rec->hl;*/
}

bool CirclePolygonCollision(Circle* circ, Ppolygon* pol) {
	// Either circle center is in polygon
	if(PointPolygonCollision(circ, pol)) {
		return true;
	}
	// or circle must touch a line of the polygon
	for(int nCorner = 0; nCorner < pol->corners.size(); nCorner++) {
		if(LineCircleCollision(&pol->corners.at(nCorner), &pol->corners.at((nCorner+1)%pol->corners.size()), circ))
			return true;
	}
	return false;
}

bool CircleRectangleCollision(Circle* circle, Rrectangle* rec) {
	return CirclePolygonCollision(circle, rec);
}

bool SeparatedByEdge(Ppolygon* pol1, Ppolygon* pol2) {
	for(int nCorner = 0; nCorner < pol1->corners.size(); nCorner++) {
		Eigen::Vector2d& start = pol1->corners.at(nCorner).pos;
		Eigen::Vector2d edge = pol1->corners.at((nCorner+1)%pol1->corners.size()).pos - start;
		bool separated = true;
		for(auto& corner : pol2->corners) {
			// Corners run clockwise, so the outer side is where the cross product is positive.
			// That needs positive sizes: a triangle with one negative side has its corners the other way round.
			// A path of length 0 has NaN corners: written this way round, it never collides.
			Eigen::Vector2d diff = corner.pos - start;
			if(edge.coeff(0)*diff.coeff(1) - edge.coeff(1)*diff.coeff(0) <= 0) {
				separated = false;
				break;
			}
		}
		if(separated) return true;
	}
	return false;
}

bool PolygonPolygonCollision(Ppolygon* pol1, Ppolygon* pol2) {
	return !SeparatedByEdge(pol1, pol2) && !SeparatedByEdge(pol2, pol1);
}

bool RectangleRectangleCollision(Rrectangle* rec1, Rrectangle* rec2) {
	return PolygonPolygonCollision(rec1, rec2);
}

bool CircleCircleCollision(Circle* circ1, Circle* circ2) {
	return (circ1->pos - circ2->pos).norm() < circ1->rad + circ2->rad;
}

bool LenientCircleCircleCollision(Circle* circ1, Circle* circ2) {
	return (circ1->pos - circ2->pos).norm() < (circ1->rad + circ2->rad)*0.99;
}

bool LenientToughCircleRectangleCollision(Circle* circ, Rrectangle* rec) {
	bool collision = CircleRectangleCollision(circ, rec);
	if(collision) return true;
	else {
		double diag = std::sqrt(2 * circ->rad * circ->rad);
		for(auto& corner : rec->corners) {
			if((circ->pos - corner.pos).norm() < diag * 0.95) return true;
		}
		return false;
	}
}

bool ConeCircleCollision(Eigen::Vector2d conePos, Eigen::Matrix2d coneRot, Eigen::Matrix2d coneAngle, double coneRad, Circle* circ) {
	Eigen::Vector2d base; base << 1, 0;
	Eigen::Vector2d relPL = coneAngle*coneRot * base;
	Eigen::Vector2d relPR = coneAngle.transpose()*coneRot * base;
	Eigen::Vector2d relCPos = circ->pos - conePos;
	if(-relPL.coeff(1)*relCPos.coeff(0) + relPL.coeff(0)*relCPos.coeff(1) < 0
		&&
		-relPR.coeff(1)*relCPos.coeff(0) + relPR.coeff(0)*relCPos.coeff(1) > 0
		)
		return true;

	Point p0(conePos);
	Point p1(conePos + coneRad*relPL);
	Point p2(conePos + coneRad*relPR);
	return LineCircleCollision(&p0, &p1, circ) || LineCircleCollision(&p0, &p2, circ);
	return false;
}
