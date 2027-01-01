#ifndef PHYSICS
#define PHYSICS

#include <extra_math.h>
#include <base.h>
#include <soldiers.h>
#include <units.h>
#include <orders.h>
#include <map.h>
#include <player.h>
#include <rng.h>

#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES
#endif

#include <Eigen/Dense>
#include <cmath>
#include <deque>
#include <omp.h>


void DampenedHarmonicOscillator(Soldier* soldier, double dt);
Eigen::Vector2d NoIPFPosTarget(Soldier* soldier);
Eigen::Vector2d PosTarget(Soldier* soldier);
void TimeStep(Soldier* soldier, double dt);
void CollisionScrying(Map* map, Unit* unit);
void ProjectileCollisionScrying(Map* map, std::vector<Projectile*> projectiles);
void ProjectileCollisionHandling(Map* map);
void KnockKnock(Soldier* sold1, Soldier* sold2);
void EvaluateRange(Soldier* sold1, Soldier* sold2, std::vector<Soldier*>* soldiers, std::vector<omp_lock_t*>* locks);
void CollisionResolution(Map* map, std::vector<Unit*>* units, std::vector<Soldier*>* soldiers, std::vector<omp_lock_t*>* locks);
void MapObjectCollisionHandling(Map* map);
double projectile_flight_time(Eigen::Vector2d r_target_rel, Eigen::Vector2d v_target, double vel_projectile);

struct Displacement{
	Eigen::Matrix2d rot;
	double t;

	Displacement(Eigen::Matrix2d rot, double t) {
		this->rot = rot;
		this->t = t;
	}
};

Displacement ShotAngle(Eigen::Vector2d r_target_rel, Eigen::Vector2d v_target, double vel_projectile, double t, double tans);

#endif