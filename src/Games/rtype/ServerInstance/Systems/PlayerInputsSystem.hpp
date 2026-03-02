/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** PlayerInputsSystem
*/

#pragma once

#include "../../../../Engine/engine_core/ECS/World.hpp"
#include "../../../../Engine/engine_core/ECS/Components/Transform.hpp"
#include "../../../../Engine/engine_core/ECS/Components/Motion.hpp"
#include "../../../../Engine/engine_core/ECS/Components/PlayerStat.hpp"
#include "../../../../Engine/engine_core/ECS/Components/BoxCollider.hpp"
#include "../Components/Health.hpp"
#include "../../shared/VisualAssetID.hpp"
#include "../Systems/TagEnum.hpp"
#include "./EnemySpawnSystem.hpp"

void PlayerInputsSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Motion>& mots,
    ecs::sparse_array<NetRendererID>& netrenders,
    ecs::sparse_array<Weapon>& weapons,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Health>& healths,
    ecs::sparse_array<BoxCollider>& colliders);
