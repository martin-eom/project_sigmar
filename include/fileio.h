#ifndef FILEIO
#define FILEIO

#include <map.h>
#include <model.h>
#include <information.h>
#include <simple_ai.h>
#include <rng.h>

#include <json.hpp>
#include <iostream>
#include <fstream>
#include <limits>
#include <list>
#include <algorithm>
#include <random>

using json = nlohmann::json;

json fromFile(std::string filename);
json MapToJson(Map* map);
void getMapObjects(json* j, Map* map);
void getPathInfo(json* j, Map* map);
void readMapObjectsFromJSON(json* j, Map* map);
void readPathInfoFromJSON(json* j, Map* map);

#endif