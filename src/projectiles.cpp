#include <projectiles.h>

ProjectileSpawnEvent SpawnProjectile(std::string soldierType, Eigen::Vector2d pos, Eigen::Vector2d vel, int lifetime, double dt, int damage, int armorPiercing, double aoerad, int tilesize) {
	Projectile* p;
	p = new Projectile(soldierType, pos, vel, lifetime, dt, damage, armorPiercing, aoerad, tilesize);
	return ProjectileSpawnEvent(p);
}
