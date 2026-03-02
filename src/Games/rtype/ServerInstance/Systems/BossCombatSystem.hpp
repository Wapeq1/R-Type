
#pragma once

#include "../../../../Engine/engine_core/ECS/World.hpp"
#include "../../../../Engine/engine_core/ECS/Components/Transform.hpp"
#include "../../../../Engine/engine_core/ECS/Components/Motion.hpp"
#include "../../../../Engine/engine_core/ECS/Components/PlayerStat.hpp"
#include "../../../../Engine/engine_core/ECS/Components/BoxCollider.hpp"
#include "../../../../Engine/engine_core/ECS/Components/NetRendererID.hpp"
#include "../../../../Engine/engine_core/ECS/Components/NetworkReplicated.hpp"
#include "../Components/Boss.hpp"
#include "../Components/Weapon.hpp"
#include "../Components/Enemy.hpp"
#include "../../shared/VisualAssetID.hpp"
#include "../Components/Health.hpp"

void BossCombatSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Motion>& mots,
    ecs::sparse_array<Boss>& bosses,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Health>& healths,
    ecs::sparse_array<NetRendererID>& renderIds,
    ecs::sparse_array<BoxCollider>& colliders
);
