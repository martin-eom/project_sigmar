#ifndef EXTRA_MATH
#define EXTRA_MATH

#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES
#endif

#include <Eigen/Dense>
#include <iostream>


//Trigonometric functions
double Angle(double sin, double cos);
double Tans(double sin, double cos);
Eigen::Matrix2d Rotation(double angle);

//Geometric objects
class Point {
public:
	virtual void ConversionEnabler() {}

	Eigen::Vector2d pos;

	Point() {};

	Point(Eigen::Vector2d pos) {
		this->pos = pos;
	}

	double x() {return pos.coeff(0);}
	double y() {return pos.coeff(1);}
};

class Straight {
public:
	bool vertical = false;
	double vertical_x = false;
	bool vertical_down = false;
	double a = 1;
	double b = 0;

	Straight() {
		a = 0;
		b = 0;
	}
	Straight(Point* p1, Point* p2) {
		if(p2->x() == p1->x()) {
			vertical = true;
			vertical_x = p1->x();
			vertical_down = p1->y() > p2->y();
		}
		else {
			a = (p2->y() - p1->y()) / (p2->x() - p1->x());
			b = p1->y() - a*p1->x();
		}
	}

	double y(double x) {
		if(vertical)
			return 0;
		return a*x + b;
	}

	double x(double y) {
		if(vertical)
			return vertical_x;
		return (y - b)/a;
	}
};

Eigen::Vector2d StraightIntersect(Straight l1, Straight l2);

class Circle : public Point {
public:
	double rad;

	Circle () {}
	Circle(Eigen::Vector2d pos, double rad) : Point(pos) {
		this->rad = rad;
	}

	void Reposition(Eigen::Vector2d pos) {
		this->pos = pos;
	}
};

class Corner : public Point { // a polygon's vertex, held by value in Ppolygon::corners
public:
	Corner(Eigen::Vector2d pos) : Point(pos) {}
};

class Ppolygon : public Point {
public:
	Eigen::Matrix2d rot;
	std::vector<Corner> corners;

	void Reposition(Eigen::Vector2d pos);
	void Rotate(Eigen::Matrix2d rot);

	Ppolygon(Eigen::Vector2d pos, Eigen::Matrix2d rot) : Point(pos) {
		this->rot = rot;
	}
};

class Triangle : public Ppolygon {
public:
	double a;
	double b;
	double gamma; // in degree
	Eigen::Matrix2d gamma_rot;

	Triangle(double a, double b, double gamma, Eigen::Vector2d pos, Eigen::Matrix2d rot) : Ppolygon(pos, rot) {
		if(a == 0) this->a = 1;
		else this->a = a;
		if(b == 0) this->b = 1;
		else this->b = b;
		if(gamma <= 0 || gamma >= 180) this->gamma = 90;
		else this->gamma = gamma;
		//M_PI
		gamma_rot = Rotation(M_PI/180*this->gamma);
		corners.reserve(3);
		corners.push_back(Corner(pos));
		Eigen::Vector2d p3(this->b, 0);
		p3 = (rot * (gamma_rot * p3)) + pos;
		corners.push_back(Corner(p3));
		Eigen::Vector2d p2(this->a, 0);
		p2 = (rot * p2) + pos;
		corners.push_back(Corner(p2));
	}

	void Reshape(double a, double b, double gamma) {
		if(a == 0) this->a = 1;
		else this->a = a;
		if(b == 0) this->b = 1;
		else this->b = b;
		if(gamma <= 0 || gamma >= 180) this->gamma = 90;
		else this->gamma = gamma;
		gamma_rot = Rotation(M_PI/180*this->gamma);
		Eigen::Vector2d p3(this->b, 0);
		p3 = (rot * (gamma_rot * p3)) + pos;
		corners.at(1).pos = p3;
		Eigen::Vector2d p2(this->a, 0);
		p2 = (rot * p2) + pos;
		corners.at(2).pos = p2;
	}
};

class Rrectangle : public Ppolygon {
public:
	double hl;	//half length
	double hw;	//half width
	double hdiag;

	Rrectangle(double hl, double hw, Eigen::Vector2d pos, Eigen::Matrix2d rot);
	Rrectangle() : Rrectangle(1, 1, Eigen::Vector2d(1.,1.), Eigen::Matrix2d::Identity()) {}

	void Reshape(double hl, double hw);
};

enum TRI_AXIS {
	TRI_A,
	TRI_B,
	TRI_GAMMA
};

enum REC_AXIS {
	REC_AXIS_WIDTH,
	REC_AXIS_HEIGHT
};


// Collision detection functions
bool LineCircleCollision(Point* l1, Point* l2, Circle* circ);
bool PointBelowLine(Point* p, Point* l1, Point* l2);
bool PointPolygonCollision(Point* p, Ppolygon* pol);
bool PointRectangleCollision(Point* p, Rrectangle* rec);
bool CirclePolygonCollision(Circle* circ, Ppolygon* pol);
bool CircleRectangleCollision(Circle* circle, Rrectangle* rec);

// Checks whether an edge of pol1 has all of pol2 on its outer side.
bool SeparatedByEdge(Ppolygon* pol1, Ppolygon* pol2);

// Convex polygons are apart exactly when an edge of one of them separates them. Touching counts as a collision.
bool PolygonPolygonCollision(Ppolygon* pol1, Ppolygon* pol2);
bool RectangleRectangleCollision(Rrectangle* rec1, Rrectangle* rec2);
bool CircleCircleCollision(Circle* circ1, Circle* circ2);
bool LenientCircleCircleCollision(Circle* circ1, Circle* circ2);
bool LenientToughCircleRectangleCollision(Circle* circ, Rrectangle* rec);
bool ConeCircleCollision(Eigen::Vector2d conePos, Eigen::Matrix2d coneRot, Eigen::Matrix2d coneAngle, double coneRad, Circle* circ);

#endif