#pragma once

#include "../../../../Engine/engine_core/ECS/World.hpp"
#include "../../../../Engine/engine_core/ECS/Components/PlayerStat.hpp"
#include "EnemySpawnSystem.hpp"

#include "../../shared/VisualAssetID.hpp"

void QuitGameSystem(ecs::World &w, const float dt, ecs::sparse_array<PlayerStat>& plys);

void EndGameSystem(ecs::World &w, const float dt, ecs::sparse_array<PlayerStat>& plys);
