#ifndef PATHFINDING
#define PATHFINDING

#include <map.h>
#include <Eigen/Dense>


enum TILEWALKER_DIRECTION {
	TW_WIDE_UP,
	TW_WIDE_DOWN,
	TW_TALL_UP,
	TW_TALL_DOWN
};

// Half the width that has to be free along a path between w1 and w2. The routes saved by the
// map editor and the path checks in the game both rely on it, so they have to agree.
double PathHalfWidth(Circle* w1, Circle* w2);

class TileWalker {
public:
	Rrectangle rec;
	grid_container* grid;
	gridpiece* end = NULL;
	gridpiece* current = NULL;
	Straight line1;
	Straight line2;
	int direction;
	int path; //current row (tall) or column (wide) index
	int lower_bound; // first column (tall) or row (wide) index for current path
	int upper_bound; // last bound column (tall) or row (wide) index for current path
	int current_ind; // current column (tall) or row (wide) index
	int start_path;
	int end_path;
	int end_ind;
	int cnt = 0;

	gridpiece* Next();
	bool End();

	void CreateRectangle(Circle* w1, Circle* w2);
	void SetLines();
	void SetDirection();
	void SetStartPoint();
	void SetEndPoint();

	TileWalker() {}
	TileWalker(Circle* w1, Circle* w2, Map* map) {
		CreateRectangle(w1, w2);
		grid = map->grids.back();
		SetLines();
		SetStartPoint();
		SetEndPoint();
	}

};


// Whether a map object blocks the path that rec covers. Waypoints and borders never do.
bool BlocksPath(MapObject* obj, Rrectangle* rec, bool hightSensitive);

// Checks every map object instead of walking the tile grids. Slower than FreePath, but also
// works in the map editor, where the grids don't exist (only Model::init creates them).
bool FreePathWithoutGrids(Circle* w1, Circle* w2, Map* map, bool hightSensitive = false);
bool FreePath(Circle* w1, Circle* w2, Map* map, bool hightSensitive = false);
gridpiece* NextTile(gridpiece* tile, gridpiece* start, gridpiece* end);
void FloydWarshallWithPathReconstruction(Map* map);
std::vector<Eigen::Vector2d> findExplicitPath(int start, int end, Map* map);
std::vector<Eigen::Vector2d> findPath(Circle* w1, Circle* w2, Map* map);

#endif