/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** CollisionSystem
*/

#include "CollisionSystem.hpp"

inline bool intersects(const BoxCollider& a, const Transform& ta, const BoxCollider& b, const Transform& tb)
{
    // std::cout << "[CollisionSystem] Player :" << std::endl;
    // std::cout << "  Top Left: " << a.positionX + ta.x << " posY: " << a.positionY + ta.y << std::endl;
    // std::cout << "  Bottom Right: " << a.positionX + ta.x + a.width << " posY: " << a.positionY + ta.y + a.height << std::endl;
    // std::cout << "[CollisionSystem] Enemy :" << std::endl;
    // std::cout << "  Top Left: " << b.positionX + tb.x << " posY: " << b.positionY + tb.y << std::endl;
    // std::cout << "  Bottom Right: " << b.positionX + tb.x + b.width << " posY: " << b.positionY + tb.y + b.height << std::endl;

    return (a.positionX + ta.x < b.positionX + tb.x + (b.width * tb.scale) &&
            a.positionX + ta.x + (a.width * ta.scale) > b.positionX + tb.x &&
            a.positionY + ta.y < b.positionY + tb.y + (b.height * tb.scale) &&
            a.positionY + ta.y + (a.height * ta.scale) > b.positionY + tb.y);
}

CollisionType getCollisionType(int tagA, int tagB)
{
    if ((tagA == TAG_PLAYER && tagB == TAG_ENEMY) ||
        (tagA == TAG_ENEMY && tagB == TAG_PLAYER)) {
        return PLAYER_ENEMY;
    }
    if ((tagA == TAG_PLAYER && tagB == TAG_ENEMY_BULLET) ||
        (tagA == TAG_ENEMY_BULLET && tagB == TAG_PLAYER)) {
        return PLAYER_ENEMY_BULLET;
    }
    if ((tagA == TAG_PLAYER && tagB == TAG_PLAYER_BULLET) ||
        (tagA == TAG_PLAYER_BULLET && tagB == TAG_PLAYER)) {
        return PLAYER_PLAYER_BULLET;
    }
    if ((tagA == TAG_ENEMY && tagB == TAG_PLAYER_BULLET) ||
        (tagA == TAG_PLAYER_BULLET && tagB == TAG_ENEMY)) {
        return ENEMY_PLAYER_BULLET;
    }
    if ((tagA == TAG_PLAYER && tagB == TAG_FORCE) ||
        (tagA == TAG_FORCE && tagB == TAG_PLAYER)) {
        return PLAYER_FORCE;
    }
    if ((tagA == TAG_PLAYER && tagB == TAG_METEOR) ||
        (tagA == TAG_METEOR && tagB == TAG_PLAYER)) {
        return PLAYER_METEOR;
    }
    if ((tagA == TAG_PLAYER_BULLET && tagB == TAG_METEOR) ||
        (tagA == TAG_METEOR && tagB == TAG_PLAYER_BULLET)) {
        return PLAYER_BULLET_METEOR;
    }
    if (tagA == TAG_METEOR && tagB == TAG_METEOR) {
        return METEOR_METEOR;
    }
    return static_cast<CollisionType>(-1);
}

void MeteorMeteorCollisionHandler(ecs::World &w, int i, int j,
    ecs::sparse_array<Health>& /*healths*/, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& /*damages*/, ecs::sparse_array<Motion>& motions)
{
    if (!motions[i] || !motions[j])
        return;
    if (tags[i]->id != TAG_METEOR || tags[j]->id != TAG_METEOR)
        return;

    constexpr float kRepelSpeed = 400.0f;
    constexpr float kMinLen = 0.001f;

    auto& transforms = w.registry.get_components<Transform>();
    if (!transforms[i] || !transforms[j])
        return;

    float dx = transforms[i]->x - transforms[j]->x;
    float dy = transforms[i]->y - transforms[j]->y;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < kMinLen) {
        dx = 1.0f;
        dy = 0.0f;
        len = 1.0f;
    }
    dx /= len;
    dy /= len;

    motions[i]->forceX = (dx * kRepelSpeed) * 100;
    motions[i]->forceY = (dy * kRepelSpeed) * 100;
    motions[j]->forceX = -(dx * kRepelSpeed) * 100;
    motions[j]->forceY = -(dy * kRepelSpeed) * 100;
}

bool NeedCollisionToBeProcessed(int i, int j,
    ecs::sparse_array<Transform>& transforms,
    ecs::sparse_array<BoxCollider>& colliders,
    ecs::sparse_array<Tag>& tags)
{
    if (!transforms[i] || !colliders[i] || !transforms[j] || !colliders[j])
        return false;
    if (colliders[i]->_unaffectedLayers.find(tags[j]->id) == colliders[i]->_unaffectedLayers.end()
        || colliders[j]->_unaffectedLayers.find(tags[i]->id) == colliders[j]->_unaffectedLayers.end())
        return false;
    return true;
}

void PlayerMeteorCollisionHandler(ecs::World &w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damages, ecs::sparse_array<Motion>& motions)
{
    (void)w;

    if (!healths[i] || !healths[j] || !healths[i]->alive ||
        !healths[j]->alive || healths[i]->invincible || healths[j]->invincible)
        return;

    constexpr float kKnockbackX = -50000.0f;
    constexpr float kKnockbackY = 0.0f;

    if (tags[i]->id == TAG_PLAYER && tags[j]->id == TAG_METEOR) {
        if (!damages[j])
            return;
        healths[i]->current -= damages[j]->amount;
        healths[i]->hit = true;
        healths[j]->current -= damages[i]->amount;

        if (motions[i]) {
            motions[i]->forceX = kKnockbackX;
            motions[i]->forceY = kKnockbackY;
        }
    } else if (tags[j]->id == TAG_PLAYER && tags[i]->id == TAG_METEOR) {
        if (!damages[i])
            return;
        healths[j]->current -= damages[i]->amount;
        healths[j]->hit = true;
        healths[i]->current -= damages[j]->amount;

        if (motions[j]) {
            motions[j]->forceX = kKnockbackX;
            motions[j]->forceY = kKnockbackY;
        }
    }
}

void PlayerBulletMeteorCollisionHandler(ecs::World &w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damages, ecs::sparse_array<Motion>& motions)
{
    (void)motions;

    constexpr float kKnockbackX = 50000.0f;
    constexpr float kKnockbackY = 0.0f;

    if (!healths[i] || !healths[j] || !healths[i]->alive ||
        !healths[j]->alive || healths[i]->invincible || healths[j]->invincible)
        return;
    if (tags[i]->id == TAG_PLAYER_BULLET && tags[j]->id == TAG_METEOR) {
        if (!damages[j])
            return;
        auto &bullet = w.registry.get_components<Bullet>();
        if (bullet[i] && bullet[i]->bulletType != Laser) {
            healths[i]->current -= damages[j]->amount;
        }
        healths[j]->current -= damages[i]->amount;
        if (motions[j]) {
            motions[j]->forceX = kKnockbackX;
            motions[j]->forceY = kKnockbackY;
        }
    } else if (tags[j]->id == TAG_PLAYER_BULLET && tags[i]->id == TAG_METEOR) {
        if (!damages[i])
            return;
        auto &bullet = w.registry.get_components<Bullet>();
        if (bullet[j] && bullet[j]->bulletType != Laser) {
            healths[j]->current -= damages[i]->amount;
        }
        healths[i]->current -= damages[j]->amount;
        if (motions[i]) {
            motions[i]->forceX = kKnockbackX;
            motions[i]->forceY = kKnockbackY;
        }
    }
}

void PlayerEnemyCollisionHandler(ecs::World &w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damages, ecs::sparse_array<Motion>& motions)
{
    (void)motions;

    if (!healths[i] || !healths[j] || !healths[i]->alive ||
        !healths[j]->alive || healths[i]->invincible || healths[j]->invincible)
        return;
    if (tags[i]->id == TAG_PLAYER && tags[j]->id == TAG_ENEMY) {
        if (!damages[j])
            return;
        healths[i]->current -= damages[j]->amount;
        healths[i]->hit = true;
        healths[j]->current -= damages[i]->amount;
        healths[j]->hit = true;
    } else if (tags[j]->id == TAG_PLAYER && tags[i]->id == TAG_ENEMY) {
        if (!damages[i])
            return;
        healths[j]->current -= damages[i]->amount;
        healths[j]->hit = true;
        healths[i]->current -= damages[j]->amount;
        healths[i]->hit = true;
    }
}

void PlayerEnemyBulletCollisionHandler(ecs::World &w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damages, ecs::sparse_array<Motion>& motions)
{
    (void)motions;

    if (!healths[i] || !healths[j] || !healths[i]->alive ||
        !healths[j]->alive || healths[i]->invincible || healths[j]->invincible)
        return;

    if (tags[i]->id == TAG_PLAYER && tags[j]->id == TAG_ENEMY_BULLET) {
        if (!damages[j])
            return;
        healths[i]->current -= damages[j]->amount;
        healths[i]->hit = true;
        healths[j]->current -= damages[i]->amount;
    } else if (tags[j]->id == TAG_PLAYER && tags[i]->id == TAG_ENEMY_BULLET) {
        if (!damages[i])
            return;
        healths[j]->current -= damages[i]->amount;
        healths[j]->hit = true;
        healths[i]->current -= damages[j]->amount;
    }
}

void EnemyPlayerBulletCollisionHandler(ecs::World &w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damages, ecs::sparse_array<Motion>& motions)
{
    (void)motions;

    if (!healths[i] || !healths[j] || !healths[i]->alive ||
        !healths[j]->alive || healths[i]->invincible || healths[j]->invincible)
        return;

    if (tags[i]->id == TAG_ENEMY && tags[j]->id == TAG_PLAYER_BULLET) {
        if (!damages[j]) return;
        healths[i]->current -= damages[j]->amount;
        healths[i]->hit = true;
        auto &bullet = w.registry.get_components<Bullet>();
        if (bullet[j] && bullet[j]->bulletType != Laser) {
            healths[j]->current -= damages[i]->amount;
        }
    } else if (tags[j]->id == TAG_ENEMY && tags[i]->id == TAG_PLAYER_BULLET) {
        if (!damages[i]) return;
        auto &bullet = w.registry.get_components<Bullet>();
        if (bullet[i] && bullet[i]->bulletType != Laser) {
            healths[i]->current -= damages[j]->amount;
        }
        healths[j]->current -= damages[i]->amount;
        healths[j]->hit = true;
    }
}

void PlayerPlayerBulletCollisionHandler(ecs::World &w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damages, ecs::sparse_array<Motion>& motions)
{
    (void)motions;

    if (!healths[i] || !healths[j] || !healths[i]->alive ||
        !healths[j]->alive || healths[i]->invincible || healths[j]->invincible)
        return;

    auto &bullets = w.registry.get_components<Bullet>();
    if (tags[i]->id == TAG_PLAYER && tags[j]->id == TAG_PLAYER_BULLET) {
        if (!damages[j] || bullets[j]->shooter == static_cast<size_t>(i))
            return;
        healths[i]->current -= damages[j]->amount;
        healths[i]->hit = true;
        auto &bullet = w.registry.get_components<Bullet>();
        if (bullet[j] && bullet[j]->bulletType != Laser) {
            healths[j]->current -= damages[i]->amount;
        }
    } else if (tags[j]->id == TAG_PLAYER && tags[i]->id == TAG_PLAYER_BULLET) {
        if (!damages[i] || bullets[i]->shooter == static_cast<size_t>(j))
            return;
        auto &bullet = w.registry.get_components<Bullet>();
        if (bullet[i] && bullet[i]->bulletType != Laser) {
            healths[i]->current -= damages[j]->amount;
        }
        healths[j]->current -= damages[i]->amount;
        healths[j]->hit = true;
    }
}

void PlayerForceCollisionHandler(ecs::World &w, int i, int j,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damages, ecs::sparse_array<Motion>& motions)
{
    (void)damages;
    (void)motions;

    if (!healths[i] || !healths[j] || !healths[i]->alive ||
        !healths[j]->alive)
        return;

    auto& forces = w.registry.get_components<Force>();
    auto& transforms = w.registry.get_components<Transform>();
    if (tags[i]->id == TAG_PLAYER && tags[j]->id == TAG_FORCE) {
        if (!forces[j] || forces[j]->attachedTo >= 0) return;
        transforms[j]->rotation = 0.f;
        forces[j]->attachedTo = i;
    } else if (tags[j]->id == TAG_PLAYER && tags[i]->id == TAG_FORCE) {
        if (!forces[i] || forces[i]->attachedTo >= 0) return;
        forces[i]->attachedTo = j;
        transforms[i]->rotation = 0.f;
    }
}

void FilterCollisionType(ecs::World &w, int i, int j,
    ecs::sparse_array<Transform>& transforms,
    ecs::sparse_array<BoxCollider>& colliders,
    ecs::sparse_array<Tag>& tags, ecs::sparse_array<Health>& healths,
    ecs::sparse_array<Damage>& damages, ecs::sparse_array<Motion>& motions)
{
    if (intersects(*colliders[i], *transforms[i], *colliders[j], *transforms[j])) {
        CollisionType collisionType = getCollisionType(tags[i]->id, tags[j]->id);

        for (const auto& [type, handler] : handlers) {
            if (type == collisionType) {
                handler(w, i, j, healths, tags, damages, motions);
                break;
            }
        }
    }
}

void CollisionSystem(ecs::World &w, const float dt,
    ecs::sparse_array<PlayerStat>& plys, ecs::sparse_array<Enemy>& enemies,
    ecs::sparse_array<Transform>& transforms, ecs::sparse_array<BoxCollider>& colliders,
    ecs::sparse_array<Health>& healths, ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Damage>& damages, ecs::sparse_array<Motion>& motions)
{
    (void)dt;
    (void)plys;
    (void)enemies;

    for (size_t i = 0; i < healths.size(); i++) {
        if (healths[i] && healths[i]->hit) {
            healths[i]->hitDuration += dt;
            if (healths[i]->hitDuration > healths[i]->hitMaxDuration) {
                healths[i]->hit = false;
                healths[i]->hitDuration = 0.f;
            }
        }
    }

    for (size_t i = 0; i < transforms.size(); i++) {
        for (size_t j = i + 1; j < transforms.size(); j++) {
            if (!NeedCollisionToBeProcessed(i, j, transforms, colliders, tags))
                continue;
            FilterCollisionType(w, i, j, transforms, colliders, tags, healths, damages, motions);
        }
    }
}
