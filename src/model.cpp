#include <model.h>
#include <order_rules.h>
#include <simple_ai.h>

void Model::init() {
	LoadSoldierTypes("config/templates/classes.json");
	LoadUnitTypes("config/templates/units.json");
	//loadDamageInfo();
	LoadSettings("config/game_settings.json");
	if(settings.auto_generate_map_grids) {
		settings.map_grids.clear();
		for(auto it: SoldierTypes) {
			auto info = it.second;
			int size = std::max(int(std::ceil(info.radius * 2)), 5);
			if(std::find(settings.map_grids.begin(), settings.map_grids.end(), size) == settings.map_grids.end())
				settings.map_grids.push_back(size);
		}
		for(auto it: SoldierTypes) {
			auto info = it.second;
			if(info.ranged_ranged) {
				int size = std::max(int(std::ceil(info.ranged_aoe * 2)), *std::min_element(settings.map_grids.begin(), settings.map_grids.end()));
				if(std::find(settings.map_grids.begin(), settings.map_grids.end(), size) == settings.map_grids.end())
					settings.map_grids.push_back(size);
			}
		}
	}
	std::sort(settings.map_grids.begin(), settings.map_grids.end());
	if(settings.map_grids.empty())
		settings.map_grids.push_back(map->optimalTileSize);
	for(auto it: SoldierTypes) {
		auto key = it.first;
		//auto info = &(it.second);
		SoldierTypes[key].tilesize = settings.map_grids.at(0);
		for(int size: settings.map_grids) {
			if(size >= SoldierTypes[key].tilesize) {
				SoldierTypes[key].tilesize = size;
				if(size >= std::ceil(SoldierTypes[key].radius * 2))
					break;
			}
		}
		std::cout << SoldierTypes[key].tag << " " << SoldierTypes[key].tilesize << "\n";
		SoldierTypes[key].projectile_tilesize = settings.map_grids.at(0);
		for(int size: settings.map_grids) {
			if(size >= SoldierTypes[key].projectile_tilesize) {
				SoldierTypes[key].projectile_tilesize = size;
				if(size >= std::ceil(SoldierTypes[key].ranged_aoe * 2))
					break;
			}
		}
	}
	std::cout << "map grid sizes:\n";
	for(auto entry: settings.map_grids) {
		std::cout << entry << " ";
	}
	std::cout << "\n--------------\n";
	map->initGrids(settings.map_grids);
	std::cout << "map grid sizes:\n";
	for(auto container: map->grids) {
		std::cout << container->tilesize << " " << container->grid.size() << " " << container->grid.at(0).size() << "\n";
	}
	std::cout << "\n--------------\n";
	map->UpdateGridsWithMapObjects();
	map->setAllNeighbours();
	// not omp_get_max_threads(): that returns what the previous game has set
	int maxThreads = std::max(1, omp_get_num_procs() - 1);
	if(settings.set_custom_omp_num_threads)
		omp_set_num_threads(std::clamp(settings.custom_omp_num_threads, 1, maxThreads));
	else
		omp_set_num_threads(maxThreads);
	std::cout << "Running on " << omp_get_max_threads() << " threads.\n";

	// has to happen before the units are created. The same seed only gives the same game on one thread
	unsigned seed = settings.random_seed ? *settings.random_seed : std::random_device{}();
	RNG::seed(seed);
	Log::Write("New game on " + map->filename + " with random seed " + std::to_string(seed) + " on " + std::to_string(omp_get_max_threads()) + " threads.");

	player1 = new Player(true, settings.player1_type);
	players.push_back(player1);
	if(player1->type == PLAYER_SIMPLEAI) {
		CreateSimpleAI(player1);
		std::cout << "Player1 is controlled by a SimpleAI.\n";
	}
	//model->player1 = player1;
	player1->model = this;
	currentPlayer = player1;
	player2 = new Player(false, settings.player2_type);
	players.push_back(player2);
	if(player2->type == PLAYER_SIMPLEAI) {
		CreateSimpleAI(player2);
		std::cout << "Player2 is controlled by a SimpleAI.\n";
	}
	//model->player2 = player2;
	player2->model = this;

}

void Model::Notify(Event* ev) {
	if(ev->type == GIVE_ORDERS_REQUEST) {
		GiveOrdersResponse(ev);
	}
	else if(ev->type == GIVE_ALL_ORDERS_REQUEST) {
		GiveAllOrdersResponse(ev);
	}
	else if(ev->type == APPEND_ORDERS_REQUEST) {
		AppendOrdersResponse(ev);
	}
	else if (ev->type == REFORM_EVENT) {
		ReformResponse(ev);
	}
	else if (ev->type == KILL_EVENT) {
		KillResponse(ev);
	}
	else if (ev->type == PROJECTILE_SPAWN_EVENT) {
		projectiles.push_back(dynamic_cast<ProjectileSpawnEvent*>(ev)->p);
	}
	else if (ev->type == TICK_EVENT) {
		//auto global_start = std::chrono::system_clock::now();
		TickResponse();
		//auto global_end = std::chrono::system_clock::now();
		//if(state != MODEL_GAME_PAUSED)
		//	time_total += std::chrono::duration<double>(global_end - global_start).count();

		//if(state == MODEL_GAME_OVER && !displayedTime) {
			//std::cout << "####### MODEL TIMING ##############\n";
			//std::cout << "total time:              " << time_total << "\n";
			//std::cout << "expected time:           " << (nticks - 3600.) / 30. << "\n";
			//std::cout << "expected time:           " << (nticks/1.) / 30. << "\n";
			//std::cout << "placing units:           " << time_placing_units << "\n";
			//std::cout << "collision scrying:       " << time_collision_scrying << "\n";
			//std::cout << "collision resolution:    " << time_collision_resolution << "\n";
			//std::cout << "map object collisions:   " << time_map_object_collision_handling << "\n";
			//std::cout << "proj. collision scrying: " << time_projectile_collision_scrying << "\n";
			//std::cout << "proj. collision handling:" << time_projectile_collision_resolution << "\n";
			//std::cout << "ranged target finding:   " << time_ranged_target_finding << "\n";
			//std::cout << "melee combat:            " << time_melee_combat << "\n";
			//std::cout << "physics step:            " << time_physics_step << "\n";
			//std::cout << "update target path:      " << time_physics_path << "\n";
			//std::cout << "order advancement:       " << time_physics_order << "\n";
			//std::cout << "soldier movement:        " << time_physics_movement << "\n";
			//std::cout << "movement free path:      " << time_physics_move_freepath << "\n";
			//std::cout << "movement indiv path:     " << time_physics_move_indiv << "\n";
			//std::cout << "movement indiv freepath: " << time_physics_indiv_freepath << "\n";
			//std::cout << "movement indiv findpath: " << time_physics_indiv_findpath << "\n";
			//std::cout << "movement findpath fp:    " << time_physics_indiv_findpath_freepath << "\n";
			//std::cout << "movement step:           " << time_physics_move_step << "\n";
			//std::cout << "movement next order:     " << time_physics_move_nextorder << "\n";
			//std::cout << "projectile hit scanning: " << time_hitscan << "\n";
			//std::cout << "individual path finding: " << time_indiv_pathing << "\n";
			//std::cout << "##################################\n";
			//em->showTimes = true;
		//	displayedTime = true;
		//}
	}
}

void Model::GiveOrdersResponse(Event* ev) {
	GiveOrdersRequest* gor = dynamic_cast<GiveOrdersRequest*>(ev);
	// in a game, players have to use GiveAllOrdersRequest, because only there the rules are checked
	if(gor->unit && (state == MODEL_SIMULATION || (state == MODEL_GAME_RUNNING && gor->_auto)))
		GiveOrders(gor->unit, gor->orders);
}

void Model::GiveOrders(Unit* unit, const std::vector<OrderPtr>& newOrders) {
	if(unit->placed) {
		// special case for units on combat order
		if(unit->orders.at(unit->currentOrder)->type == ORDER_ATTACK) {
			unit->ResetCharging();
		}
		// deleting all future orders as well as the current one
		while(unit->orders.size() > unit->currentOrder) unit->orders.pop_back();
		// setting a new current order to the current unit position as starting point for the pathfinding calculation
		Eigen::Matrix2d transitionRot = unit->rot;
		if(!newOrders.empty()) {
			Eigen::Vector2d dir = newOrders.at(0)->pos - unit->pos;
			if(dir.norm() > 1e-6)
				transitionRot = Rotation(Angle(dir.y() / dir.norm(), dir.x() / dir.norm()));
		}
		if(!newOrders.empty() && newOrders.at(0)->type == ORDER_ATTACK)
			unit->orders.push_back(std::make_shared<MoveOrder>(unit->pos, transitionRot, MOVE_PASSINGTHROUGH, true, false, newOrders.at(0)->target));
		else
			unit->orders.push_back(std::make_shared<MoveOrder>(unit->pos, transitionRot, MOVE_PASSINGTHROUGH, true, false));
	}
	// appending the new orders
	for(const auto& order : newOrders) {
		if(order->type == ORDER_ATTACK) {
			order->setCombat();
			Unit* target = dynamic_cast<AttackOrder*>(order.get())->target;
			order->pos = target->pos;
		}
		unit->orders.push_back(order);
	}

	// preparing unplaced units
	if(!unit->placed) unit->currentOrder = 0;
	Order* o = unit->orders.at(unit->currentOrder).get();
	for(auto row : unit->soldiers) {
		for(auto soldier : row) {
			if(soldier->placed && soldier->alive) {
				if(soldier->currentOrder == unit->currentOrder) {
					soldier->arrived = false;
				}
			}
		}
	}

	unit->nSoldiersArrived = 0;
	// reforming so that the new position targets are set
	if(unit->placed) {
		unit->Reform();
		unit->MoveTarget();
	}
}

void Model::AppendOrdersResponse(Event* ev) {
	switch(state) {
	case MODEL_SIMULATION: {
		AppendOrdersRequest* oev = dynamic_cast<AppendOrdersRequest*>(ev);
		Unit* unit = oev->unit;
		if(unit) {
			for(const auto& order : oev->orders) {
				if(order->type == ORDER_ATTACK) {
					Unit* target = dynamic_cast<AttackOrder*>(order.get())->target;
					order->pos = target->pos;
				}
				unit->orders.push_back(order);
			}
		}
		break;}
	}
}

void Model::ReformResponse(Event* ev) {
	switch(state) {
	case MODEL_SIMULATION:
	case MODEL_GAME_RUNNING: {
		for(auto player : players) {
			for(auto unit : player->units) {
				if(unit->placed) {
					unit->Reform();
					unit->MoveTarget();
				}
			}
		}
		break;}
	}
}

void Model::KillResponse(Event* ev) {
	KillEvent* kev = dynamic_cast<KillEvent*>(ev);
	Soldier* soldier = kev->soldier;
	if(soldier->alive) {
		Unit* unit = soldier->unit;
		soldier->alive = false;
		unit->nLiveSoldiers--;
		if(soldier->currentOrder == 0)
			unit->nSoldiersOnFirstOrder--;
		if(soldier->arrived && soldier->currentOrder == unit->currentOrder)
			unit->nSoldiersArrived--;
		std::erase(soldier->unit->liveSoldiers, soldier);
	}
}

void Model::TickResponse() {
	if(state != MODEL_GAME_PAUSED && state != MODEL_GAME_READY_TO_START)
		nticks++;

	// determining if game over
	GameStateCheck();
	//auto time = TimeFunction(std::bind(&Model::GameStateCheck, this));
	//auto time = TimeFunction([&]() {GameStateCheck();});
	//if(state != MODEL_GAME_PAUSED)
	//	time_check_game_over += time;


	switch(state) {
	case MODEL_SIMULATION:
	case MODEL_GAME_RUNNING: {

		// not in the tick they hit in: the view still draws them after that tick and then lets go of them
		RemoveDeadProjectiles();

		//placing units
		PlaceUnits();
		//time = TimeFunction(std::bind(&Model::PlaceUnits, this));
		//if(state != MODEL_GAME_PAUSED)
		//	time_placing_units += time;

		//deleting obsolete orders
		for(auto unit: units) {
			if(unit->placed && !unit->nSoldiersOnFirstOrder && unit->nLiveSoldiers) unit->DeleteObsoleteOrder();
		}

		//mapping soldiers to grid
		MapSoldiersToGrid();
		//time = TimeFunction(std::bind(&Model::MapSoldiersToGrid, this));
		//if(state != MODEL_GAME_PAUSED)
		//	time_collision_scrying += time;

		//resolving collisions between soldiers and creating enemy neighbourlists
		//auto start = std::chrono::system_clock::now();
		CollisionResolution(map, &units, &soldiers, &soldier_locks);
		//auto end = std::chrono::system_clock::now();
		//if(state != MODEL_GAME_PAUSED)
		//	time_collision_resolution += std::chrono::duration<double>(end - start).count();

		//resolving collisions with map objects
		//start = std::chrono::system_clock::now();
		MapObjectCollisionHandling(map);
		//end = std::chrono::system_clock::now();
		//if(state != MODEL_GAME_PAUSED)
		//	time_map_object_collision_handling += std::chrono::duration<double>(end - start).count();

		//mapping projectiles to grid
		//start = std::chrono::system_clock::now();
		ProjectileCollisionScrying(map, projectiles);
		//end = std::chrono::system_clock::now();
		//if(state != MODEL_GAME_PAUSED)
		//	time_projectile_collision_scrying += std::chrono::duration<double>(end - start).count();

		//resolving projectile collisions
		//start = std::chrono::system_clock::now();
		ProjectileCollisionHandling(map);
		//end = std::chrono::system_clock::now();
		//if(state != MODEL_GAME_PAUSED)
		//	time_projectile_collision_resolution += std::chrono::duration<double>(end - start).count();

		//physics step
		//start = std::chrono::system_clock::now();
		int n_units = units.size();
		#pragma omp parallel for default(shared)
		for(int n_unit = 0; n_unit < n_units; n_unit++) {
			Unit* unit = units.at(n_unit);
			if(unit->placed) {
				//moving unit target if combat has already started every so often to keep up with moving units
				//auto sub_start = std::chrono::system_clock::now();
				if(unit->orders.at(unit->currentOrder)->_combat) {
					unit->UpdateTargetPath(map, em);
				}
				//auto sub_end = std::chrono::system_clock::now();
				//if(state != MODEL_GAME_PAUSED)
				//	time_physics_path += std::chrono::duration<double>(sub_end - sub_start).count();
				//advancing order
				//sub_start = std::chrono::system_clock::now();
				if(unit->CurrentOrderCompleted()) {
					unit->AdvanceOrder(map);
				}
				//sub_end = std::chrono::system_clock::now();
				//if(state != MODEL_GAME_PAUSED)
				//	time_physics_order += std::chrono::duration<double>(sub_end - sub_start).count();
				//individual movement
				//sub_start = std::chrono::system_clock::now();
				unit->SoldierMovement(map, dt);//, &time_physics_move_freepath, &time_physics_move_indiv, 
					//&time_physics_move_step, &time_physics_move_nextorder, &time_physics_indiv_freepath,
					//&time_physics_indiv_findpath, &time_physics_indiv_findpath_freepath);
				unit->UpdatePos();
				unit->UpdateVel();
				//sub_end = std::chrono::system_clock::now();
				//if(state != MODEL_GAME_PAUSED)
				//	time_physics_movement += std::chrono::duration<double>(sub_end - sub_start).count();
			}
		}
		//end = std::chrono::system_clock::now();
		//if(state != MODEL_GAME_PAUSED)
		//	time_physics_step += std::chrono::duration<double>(end - start).count();

		//ranged target finding
		RangedTargetFinding();

		MeleeCombat();
		//time = TimeFunction(std::bind(&Model::MeleeCombat, this));
		//if(state != MODEL_GAME_PAUSED)
		//	time_melee_combat += time;

		Shooting();
		//time = TimeFunction(std::bind(&Model::Shooting, this));
		//if(state != MODEL_GAME_PAUSED)
		//	time_ranged_target_finding += time;

		ProjectileHitResolution();
		//time = TimeFunction(std::bind(&Model::ProjectileHitResolution, this));
		//if(state != MODEL_GAME_PAUSED)
		//	time_hitscan += time;

		DamageResolution();
		AdvanceProjectiles();
		map->Cleangrid();	// do it later and use it for target detection? yes

		// units reform every 5 seconds of game time
		ticksSinceReform++;
		if(ticksSinceReform >= 5*em->fps) {
			ticksSinceReform = 0;
			ReformEvent re;
			em->Post(&re);
		}
		break;}
	}
}

void Model::CreateSimpleAI(Player* player) {
	simpleAIs.push_back(new SimpleAI(player, this, this->em));
}

Model::~Model() {
	// Projectiles are owned by model. ProjectileAnimations
	// are owned (and freed) by ~View.
	for(auto projectile : projectiles) delete projectile;
	projectiles.clear();

	for(auto ai : simpleAIs) delete ai;
	simpleAIs.clear();

	for(auto player : players) delete player;
	players.clear();
	units.clear();
	soldiers.clear();
	player1 = NULL; player2 = NULL; currentPlayer = NULL;

	for(auto lock : unit_locks) {
		omp_destroy_lock(lock);
		delete lock;
	}
	unit_locks.clear();
	for(auto lock : soldier_locks) {
		omp_destroy_lock(lock);
		delete lock;
	}
	soldier_locks.clear();

	// map belongs to server.cpp.
}

void Model::GameStateCheck() {
	switch(state) {
	case MODEL_GAME_READY_TO_START: {
		state = MODEL_GAME_PAUSED;
		GamePausedEvent gpe;
		em->Post(&gpe);
		break;
	}
	case MODEL_GAME_RUNNING:
		if(toNextState.done()) {
			int sumLife1 = 0; 
			int sumLife2 = 0;
			for(auto unit : player1->units) sumLife1 += unit->nLiveSoldiers;
			for(auto unit : player2->units) sumLife2 += unit->nLiveSoldiers;
			if(sumLife1 == 0 || sumLife2 == 0) {
				state = MODEL_GAME_OVER;
				if(sumLife1 == 0) {
					if(sumLife2 == 0) result = "Game Over: Draw";
					else result = "Game Over: Player 2 wins";
				}
				else result = "Game Over: Player 1 wins";
			}
			else {
				state = MODEL_GAME_PAUSED;
				if(!currentPlayer)
					currentPlayer = player1;
				else if(currentPlayer == player1)
					currentPlayer = player2;
				else
					currentPlayer = player1;
				GamePausedEvent gpe;
				em->Post(&gpe);
				toNextState.reset();
			}
		}
		else {
			toNextState.decrement();
		}
		break;
	}
}

void Model::GiveAllOrdersResponse(Event* ev) {
	GiveAllOrdersRequest* gaor = dynamic_cast<GiveAllOrdersRequest*>(ev);
	if(!ordersAllowed(this, gaor->player, gaor->orderList)) {
		Log::Write(std::string("Rejected the orders of player ") + (gaor->player == player1 ? "1" : "2") + ".");
		return;
	}
	for(int n_unit = 0; n_unit < gaor->orderList.size(); n_unit++) {
		const std::vector<OrderPtr>& orders = gaor->orderList.at(n_unit);
		if(orders.size() > 0)
			GiveOrders(gaor->player->units.at(n_unit), orders);
	}
	state = MODEL_GAME_RUNNING;
	toNextState.reset();
}

void Model::PlaceUnits() {
	for(auto player : players) {
		for(auto unit : player->units) {
			if(!unit->placed) {
				if(!unit->orders.empty()) {
					Order* o = unit->orders.at(0).get();
					if(o->type == ORDER_MOVE) {	// this is only triggered in simulation mode, if you try to place a unit with an attack order
						unit->Place(o->pos, o->rot);
					}
				}
			}
		}
	}
}

void Model::MapSoldiersToGrid() {
	for(auto unit : units) {
		if(unit->placed) {
			CollisionScrying(map, unit);
		}
	}
}

void Model::MeleeCombat() {
	for(auto unit : units) {
		if(unit->placed) {
			for(auto row : unit->soldiers) {
				for(auto soldier : row) {
					if(soldier->alive) {
						std::vector<SoldierNeighbourContainer> targets;
						std::vector<SoldierNeighbourContainer> notInCone;
						soldier->meleeSwingTarget = NULL;
						if(soldier->melee) {
							soldier->ChooseMeleeTargetsByRangeAndCone(&targets, &notInCone);
							soldier->HandleCharging(&targets);
							soldier->CheckIfPathToTarget(map);
							soldier->ResolveAttacks(this, &targets);
						}
					}
				}
			}
		}
	}
}

void Model::RangedTargetFinding() {
	for(auto unit: units) {
		if(unit->placed && unit->ranged && unit->rangedTargetUpdateTimer.decrement()) {
			unit->rangedTarget = NULL;
			if(!unit->UseOrderTarget(map)) {
				unit->FindRangedTarget(players);
			}
			unit->rangedTargetUpdateTimer.reset();
		}
	}
}

void Model::Shooting() {
	for(auto unit : units) {
		if(unit->ranged) {
			for(auto soldier : unit->liveSoldiers) {
				if(unit->rangedTarget) {
					soldier->GetValidTargetRangedTarget();
					soldier->FireOrReloadIfPossible(map, em);
				}
				else {
					soldier->rangedTarget = NULL;
					if(soldier->CanReload())
						soldier->ReloadTimer.decrement();
				}
			}
		}
	}
}

void Model::ProjectileHitResolution() {
	for(auto projectile : projectiles) {
		if(projectile->dead) {
			for(auto soldier : projectile->targets) {
				double hitChance = settings.ranged_base_attack - 0.01*soldier->rangedDefense;
				hitChance = std::min(std::max(settings.min_hit_chance, hitChance), settings.max_hit_chance);
				if(RNG::uniformDouble(0, 1) < hitChance) {
					double dmg = projectile->damage;
					dmg = dmg * (0.01*projectile->armorPiercing + (1 - 0.01*projectile->armorPiercing) * (1 - 0.01*soldier->armor));
					damages.push(DamageTick(soldier, dmg));
				}
			}
			projectile->targets.clear();
		}
	}
}

void Model::RemoveDeadProjectiles() {
	std::erase_if(projectiles, [](Projectile* projectile) {
		if(!projectile->dead) return false;
		delete projectile;
		return true;
	});
}

void Model::AdvanceProjectiles() {
	for(auto projectile : projectiles) {
		if(!projectile->dead) projectile->advance();
	}
}

void Model::DamageResolution() {
	while(!damages.empty()) {
		DamageTick d = damages.front();
		d.soldier->hp -= d.dmg;
		if(d.soldier->hp <= 0) {
			KillEvent e(d.soldier);
			em->Post(&e);
		}
		damages.pop();
	}
}
