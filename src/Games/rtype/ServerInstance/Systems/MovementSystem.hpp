/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** MovementSystem
*/

#pragma once

#include "../../../../Engine/engine_core/ECS/World.hpp"
#include "../../../../Engine/engine_core/ECS/Components/Transform.hpp"
#include "../../../../Engine/engine_core/ECS/Components/Motion.hpp"
#include "../../../../Engine/engine_core/ECS/Components/PlayerStat.hpp"
#include "../../../../Engine/engine_core/ECS/Components/Tags.hpp"
#include "TagEnum.hpp"
#include "../../shared/Components.hpp"
#include "../Components/Enemy.hpp"
#include "../../shared/VisualAssetID.hpp"
#include "../Components/Bullet.hpp"
#include "../Components/Health.hpp"
#include <random>

#define TARGET_X 800

void MovementSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Motion>& mots,
    ecs::sparse_array<Enemy>& enemies,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Health>& healths,
    ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Bullet>& bullets,
    ecs::sparse_array<Rotator>& rotators,
    ecs::sparse_array<Force>& forces
);