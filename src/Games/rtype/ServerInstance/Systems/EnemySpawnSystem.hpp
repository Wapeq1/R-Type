/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** EnemySpawnSystem
*/

#pragma once

#include "../../../../Engine/engine_core/ECS/World.hpp"
#include "../../../../Engine/engine_core/ECS/Components/Transform.hpp"
#include "../../../../Engine/engine_core/ECS/Components/Motion.hpp"
#include "../../../../Engine/engine_core/ECS/Components/PlayerStat.hpp"
#include "../../../../Engine/engine_core/ECS/Components/NetworkReplicated.hpp"
#include "../../../../Engine/engine_core/ECS/Components/NetRendererID.hpp"
#include "../../../../Engine/engine_core/ECS/Components/BoxCollider.hpp"
#include "../../../../Engine/engine_core/ECS/Components/Tags.hpp"
#include "../../shared/VisualAssetID.hpp"
#include "../../shared/Components.hpp"
#include "../Components/Enemy.hpp"
#include "../Components/Health.hpp"
#include "../Components/Weapon.hpp"
#include "../../shared/VisualAssetID.hpp"
#include "../Components/Damage.hpp"
#include "../Components/Boss.hpp"
#include "../Components/Chrono.hpp"
#include "TagEnum.hpp"
#include <random>

void EnemySpawnSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Chrono>& chronos,
    ecs::sparse_array<PlayerStat>& plys);

void SpawnVPattern(ecs::World &w, std::mt19937& rng);
void SpawnShooters(ecs::World &w, std::mt19937& rng);
void SpawnTrackers(ecs::World &w, std::mt19937& rng);
void SpawnMeteors(ecs::World &w, std::mt19937& rng);

const std::unordered_map<int, std::function<void(ecs::World&, std::mt19937&)>> spawnFunctions = {
    { 0, SpawnVPattern },
    { 1, SpawnShooters },
    { 2, SpawnTrackers },
    { 3, SpawnMeteors }
};

struct BossSpawnState {
    bool morgotSpawned = false;
    bool castorSpawned = false;
    int phase = 0;
    int level = 1;
};
