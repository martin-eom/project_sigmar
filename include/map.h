#ifndef MAP
#define MAP

//#include <base.h>
#include <soldiers.h>
#include <units.h>
#include <extra_math.h>
#include <debug.h>
#include <projectiles.h>

#include <iostream>
#include <vector>
#include <algorithm>
#include <Eigen/Dense>

enum MAP_OBJECT_TYPES {
	MAP_NONE,
	MAP_TRIANGLE,
	MAP_RECTANGLE,
	MAP_BORDER,
	MAP_DEPLOYMENT_ZONE,
	MAP_CIRCLE,
	MAP_WAYPOINT
};

int legalizeIndex(int ind, int bound);

class Map;

class MapObject {
public:
	int type;
	int ID;
	bool high = true;
	virtual void AutoWaypoints(double rad, Map* map) {}
	void toggle_high() {
		high = !high;
	};
	MapObject() {type = MAP_NONE;}

	virtual MapObject* clone() = 0;	// exact copy, owned by the caller
	// a further object made from this one, owned by the caller
	virtual MapObject* duplicate() {return clone();}

	virtual ~MapObject() = default;
};

class MapCircle : public MapObject, public Circle {
public:
	MapCircle(Eigen::Vector2d pos, double rad) : MapObject(), Circle(pos, rad) {type = MAP_CIRCLE;}
	MapObject* clone() override {return new MapCircle(*this);}
	void AutoWaypoints(double rad, Map* map);
};

class MapWaypoint : public MapCircle {
public:
	bool _auto;
	MapWaypoint(Eigen::Vector2d pos, double rad) : MapCircle(pos, rad) {_auto = false; type = MAP_WAYPOINT;}
	MapObject* clone() override {return new MapWaypoint(*this);}
	// placed by hand, so recalculating the automatic waypoints must not delete it
	MapObject* duplicate() override {
		MapWaypoint* wp = new MapWaypoint(*this);
		wp->_auto = false;
		return wp;
	}
};

class MapTriangle : public MapObject, public Triangle {
public:
	MapTriangle(double a, double b, double gamma, Eigen::Vector2d pos, Eigen::Matrix2d rot) : MapObject(), Triangle(a, b, gamma, pos, rot) {type = MAP_TRIANGLE;}
	MapObject* clone() override {return new MapTriangle(*this);}
	void AutoWaypoints(double rad, Map* map);
};

class MapRectangle : public MapObject, public Rrectangle {
public:
	MapRectangle(double hl, double hw, Eigen::Vector2d pos, Eigen::Matrix2d rot) : MapObject(), Rrectangle(hl, hw, pos, rot) {type = MAP_RECTANGLE;}
	MapObject* clone() override {return new MapRectangle(*this);}
	void AutoWaypoints(double rad, Map* map);
};

class MapBorder : public MapRectangle {
public:
	MapBorder(double hl, double hw, Eigen::Vector2d pos, Eigen::Matrix2d rot) : MapRectangle(hl, hw, pos, rot) {type = MAP_BORDER;}
	MapObject* clone() override {return new MapBorder(*this);}
	// an ordinary obstacle, so switching off the borders must not remove it
	MapObject* duplicate() override {
		MapRectangle* rec = new MapRectangle(*this);
		rec->type = MAP_RECTANGLE;
		return rec;
	}
};

class DeploymentZone : public MapRectangle {
public:
	int player_id = 0;
	DeploymentZone(double hl, double hw, Eigen::Vector2d pos, Eigen::Matrix2d rot) : MapRectangle(hl, hw, pos, rot) {type = MAP_DEPLOYMENT_ZONE;}
	MapObject* clone() override {return new DeploymentZone(*this);}
	DeploymentZone(double hl, double hw, Eigen::Vector2d pos, Eigen::Matrix2d rot, int player_id) : DeploymentZone(hl, hw, pos, rot) {
		this->player_id = player_id;
	}
};

class gridpiece{
public:
	std::vector<Soldier*> soldiers;
	std::vector<Soldier*> p1Soldiers;
	std::vector<Soldier*> p2Soldiers;
	std::vector<MapObject*> mapObjects;
	std::vector<Projectile*> projectiles;
	// each pair of neighbouring tiles is listed once in neighbours, and the other way round in redundantNeighbours
	std::vector<std::vector<gridpiece*>> neighbours;
	std::vector<std::vector<gridpiece*>> redundantNeighbours;
	Rrectangle* rec;
	int nrow;
	int ncol;
};

class grid_container{
public:
	int tilesize;
	int nrows;
	int ncols;
	std::vector<std::vector<gridpiece*>> grid;
};

class Map {
public:
	static constexpr int optimalTileSize = 31;
	std::string filename;	// empty if the map wasn't loaded from a file
	int width;
	int height;
	std::vector<grid_container*> grids;
	std::vector<MapObject*> mapObjects;
	std::vector<MapWaypoint*> waypoints;
	std::vector<MapBorder*> borders;
	std::vector<DeploymentZone*> deploymentZones;
	std::vector<std::vector<float>> wp_path_dist;
	std::vector<std::vector<int>> wp_path_next;
		
	void Cleangrid();
	void Assign(Soldier* soldier, int i, int j, grid_container* grid);
	void ProjectileAssign(Projectile* projectile, int i, int j, grid_container* grid);
	void AddMapObject(MapObject* obj, bool update = false);
	void UpdateGridsWithMapObjects();
	void RemoveMapObject(MapObject* obj);
	bool Borders();
	void toggelBorders();
	void initGrids(std::vector<int> tilesizes);
	void setAllNeighbours();
	grid_container* getGrid(int tilesize);

private:
	void setNeighbours(grid_container* grid, int n_grid);
	void createBorders();
	void init();
		
public:
	Map(int width, int height, int tilesize) {
		this->width = width;
		this->height = height;
		init();
	}

	Map(int width, int height) : Map(width, height, optimalTileSize) {}
	Map(std::string filename);	//defined in fileio.cpp
	~Map();
};

void SoldierCircleCollision(Soldier* soldier, Circle* circle);

enum COLLISION_TYPES {
	COLLISION_EDGE,
	COLLISION_CORNER
};

void SoldierPolygonCollision(Soldier* soldier, Ppolygon* pol);
void SoldierRectangleCollision(Soldier* soldier, Rrectangle* rec);

/*void PolygonAutoWaypoints(Polygon* pol, double rad, Map* map) {
	
}*/

void AutoWaypoints(double rad, Map* map);

#endif