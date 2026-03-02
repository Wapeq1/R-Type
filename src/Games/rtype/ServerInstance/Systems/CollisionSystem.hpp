/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** CollisionSystem
*/

#pragma once

#include "../../../../Engine/engine_core/ECS/World.hpp"
#include "../../../../Engine/engine_core/ECS/Components/PlayerStat.hpp"
#include "../../../../Engine/engine_core/ECS/Components/BoxCollider.hpp"
#include "../../../../Engine/engine_core/ECS/Components/Transform.hpp"
#include "../../../../Engine/engine_core/ECS/Components/Tags.hpp"
#include "../../../../Engine/engine_core/ECS/Components/Motion.hpp"
#include "../Components/Enemy.hpp"
#include "../Components/Weapon.hpp"
#include "../Components/Damage.hpp"
#include "../Components/Bullet.hpp"
#include "../../shared/Components.hpp"
#include "TagEnum.hpp"
#include "../Components/Health.hpp"
#include "../../shared/VisualAssetID.hpp"
#include <cmath>

void CollisionSystem(ecs::World &w, const float dt,
    ecs::sparse_array<PlayerStat>& plys, ecs::sparse_array<Enemy>& enemies,
    ecs::sparse_array<Transform>& transforms, ecs::sparse_array<BoxCollider>& colliders,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damages, ecs::sparse_array<Motion>& motions);

enum CollisionType {
    PLAYER_ENEMY,
    PLAYER_ENEMY_BULLET,
    ENEMY_PLAYER_BULLET,
    // Bonus
    PLAYER_PLAYER_BULLET,
    PLAYER_FORCE,
    PLAYER_METEOR,
    PLAYER_BULLET_METEOR,
    METEOR_METEOR
};

void PlayerEnemyCollisionHandler(ecs::World& w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damage, ecs::sparse_array<Motion>& motions);
void PlayerEnemyBulletCollisionHandler(ecs::World& w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damage, ecs::sparse_array<Motion>& motions);
void EnemyPlayerBulletCollisionHandler(ecs::World& w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damage, ecs::sparse_array<Motion>& motions);
void PlayerPlayerBulletCollisionHandler(ecs::World& w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damage, ecs::sparse_array<Motion>& motions);
void PlayerForceCollisionHandler(ecs::World &w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damage, ecs::sparse_array<Motion>& motions);
void PlayerMeteorCollisionHandler(ecs::World &w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damage, ecs::sparse_array<Motion>& motions);
void PlayerBulletMeteorCollisionHandler(ecs::World &w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damage, ecs::sparse_array<Motion>& motions);
void MeteorMeteorCollisionHandler(ecs::World &w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damage, ecs::sparse_array<Motion>& motions);

const std::unordered_map<CollisionType, std::function<void(ecs::World&, int, int,
    ecs::sparse_array<Health>&, ecs::sparse_array<Tag>&, ecs::sparse_array<Damage>&,
    ecs::sparse_array<Motion>&)>> handlers = {
    { PLAYER_ENEMY, PlayerEnemyCollisionHandler },
    { PLAYER_ENEMY_BULLET, PlayerEnemyBulletCollisionHandler },
    { ENEMY_PLAYER_BULLET, EnemyPlayerBulletCollisionHandler },
    { PLAYER_PLAYER_BULLET, PlayerPlayerBulletCollisionHandler },
    { PLAYER_FORCE, PlayerForceCollisionHandler },
    { PLAYER_METEOR, PlayerMeteorCollisionHandler },
    { PLAYER_BULLET_METEOR, PlayerBulletMeteorCollisionHandler },
    { METEOR_METEOR, MeteorMeteorCollisionHandler }
};
