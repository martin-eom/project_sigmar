#ifndef MODEL
#define MODEL

#include <base.h>
#include <soldiers.h>
#include <units.h>
#include <map.h>
#include <physics.h>
#include <player.h>
#include <vector>
#include <pathfinding.h>
#include <projectiles.h>
#include <information.h>
#include <rng.h>
#include <logger.h>

#include <cstdlib>
#include <map>
#include <chrono>


struct DamageTick {
	Soldier* soldier;
	double dmg;

	DamageTick(Soldier* soldier, double dmg) {
		this->soldier = soldier;
		this->dmg = dmg;
	}
};

enum MODEL_STATES {
	MODEL_SIMULATION,
	MODEL_GAME_READY_TO_START,
	MODEL_GAME_PAUSED,
	MODEL_GAME_RUNNING,
	MODEL_GAME_OVER
};

class SimpleAI;

class Model : public Listener{
	public:
		std::map<std::string, SoldierInformation> SoldierTypes;
		std::map<std::string, UnitInformation> UnitTypes;
		SettingsInformation settings;
		AnimationInformation damageInfo;

		std::vector<Player*> players;
		Player* player1;
		Player* player2;
		Player* currentPlayer;
		std::vector<Unit*> units;
		std::vector<Soldier*> soldiers;
		std::vector<omp_lock_t*> soldier_locks;
		std::vector<omp_lock_t*> unit_locks;
		Map* map;
		double* dt;
		std::queue<DamageTick> damages;
		std::vector<Projectile*> projectiles;
		int state;
		Timer toNextState = Timer(900);
		std::string result;

		int nticks = 0;
		int ticksSinceReform = 0;
		//double time_check_game_over = 0;
		//double time_placing_units = 0;
		//double time_collision_scrying = 0;
		//double time_collision_resolution = 0;
		//double time_map_object_collision_handling = 0;
		//double time_projectile_collision_scrying = 0;
		//double time_projectile_collision_resolution = 0;
		//double time_total = 0;
		//double time_ranged_target_finding = 0;
		//double time_melee_combat = 0;
		//double time_physics_step = 0;
		//double time_physics_path = 0;
		//double time_physics_order = 0;
		//double time_physics_movement = 0;
		//double time_physics_move_freepath = 0;
		//double time_physics_move_indiv = 0;
		//double time_physics_indiv_freepath = 0;
		//double time_physics_indiv_findpath = 0;
		//double time_physics_indiv_findpath_freepath = 0;
		//double time_physics_move_step = 0;
		//double time_physics_move_nextorder = 0;
		//double time_hitscan = 0;
		//double time_indiv_pathing = 0;
		//bool displayedTime = false;

		std::vector<SimpleAI*> simpleAIs;

		void LoadSoldierTypes(std::string filename);
		void LoadUnitTypes(std::string filename);
		void LoadArmyLists(std::string filename);
		void LoadDamageInfo();
		void LoadSettings(std::string filename);
		void CreateSimpleAI(Player* player);
		void init();

		void GameStateCheck();
		void PlaceUnits();
		void MapSoldiersToGrid();
		void RangedTargetFinding();
		void MeleeCombat();
		void Shooting();
		void ProjectileHitResolution();
		void DamageResolution();
		void RemoveDeadProjectiles();
		void AdvanceProjectiles();
	
		void GiveOrders(Unit* unit, const std::vector<OrderPtr>& newOrders);
		void GiveOrdersResponse(Event* ev);
		void GiveAllOrdersResponse(Event* ev);
		void AppendOrdersResponse(Event* ev);
		void ReformResponse(Event* ev);
		void KillResponse(Event* ev);
		void TickResponse();

		Model(EventManager* em, Map* map) : Listener(em) {
			this->map = map;
			dt = &(em->dt);
			state = MODEL_SIMULATION;
		}

		~Model();
	
	private:
		virtual void Notify(Event* ev);
};

class MapEditorModel {
public:
	void loadSettings(std::string filename);

	MapEditorSettingsInformation settings;

	MapEditorModel() {}

	void init() {
		loadSettings("config/map_editor_settings.json");
	}
};


#endif