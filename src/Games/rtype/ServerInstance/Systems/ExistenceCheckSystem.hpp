/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** ExistenceCheckSystem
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
#include "EnemySpawnSystem.hpp"
#include "../Components/Bullet.hpp"
#include "../Components/Health.hpp"
#include "../Components/Boss.hpp"
#include "../Components/Health.hpp"
#include "../Components/Weapon.hpp"
#include "../Components/Damage.hpp"
#include "TagEnum.hpp"
#include <random>

void ExistenceCheckSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Health>& healths,
    ecs::sparse_array<Enemy>& enemies,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Transform>& transforms,
    ecs::sparse_array<Bullet>& bullets,
    ecs::sparse_array<Force>& forces,
    ecs::sparse_array<Tag>& tags
    );

void HearbeatReceiverSystem(ecs::World &w, const float dt, ecs::sparse_array<PlayerStat>& plys);
