/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** MovementSystem
*/

#include "MovementSystem.hpp"
#include <limits>
#include <cmath>
#include <algorithm>

inline bool isShooterEnemy(const Enemy& e)
{
    return e.type == EnemyType::Shooter;
}

int findNearestPlayerIndexByY(const Transform& enemyT,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Motion>& mots,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Health>& healths)
{
    float bestDistance = std::numeric_limits<float>::infinity();
    int bestIndex = -1;

    for (size_t j = 0; j < plys.size(); ++j) {
        if (!plys[j] || !tarr[j] || !mots[j] || !healths[j] || !healths[j]->alive)
            continue;

        const float dY = std::abs(tarr[j]->y - enemyT.y);
        if (dY < bestDistance) {
            bestDistance = dY;
            bestIndex = static_cast<int>(j);
        }
    }
    return bestIndex;
}

void updateShooterVerticalTracking(Enemy& e, const Transform& enemyT, Motion& enemyM, float targetY)
{
    // Ajuster la position Y pour aligner avec le joueur
    e.baseY = targetY;

    if (enemyT.y >= e.baseY + e.YVariation) {
        e.dir = -1;
    } else if (enemyT.y <= e.baseY - e.YVariation) {
        e.dir = 1;
    }
    enemyM.forceY = 500.0f * e.dir;
}

void updateShooterHorizontalMove(const Transform& enemyT, Motion& enemyM)
{
    // Aller vers la gauche jusqu'à TARGET_X
    if (enemyT.x > TARGET_X)
        enemyM.forceX = -500.0f;
    else
        enemyM.forceX = 0.0f;
}

static bool isShooterAtIndex(
    size_t idx,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Enemy>& enemies)
{
    return enemies[idx] && tarr[idx] && enemies[idx]->type == EnemyType::Shooter;
}

static float computeShooterRepulsionY(
    size_t selfIdx,
    const Transform& selfT,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Enemy>& enemies)
{
    constexpr float kMinSpacingY = 120.0f;       // distance minimale entre shooters (en unités monde)
    constexpr float kRepulseStrength = 1200.0f; // intensité de la répulsion

    float accum = 0.0f;

    for (size_t j = 0; j < tarr.size(); ++j) {
        if (j == selfIdx)
            continue;
        if (!isShooterAtIndex(j, tarr, enemies))
            continue;

        const float dy = selfT.y - tarr[j]->y;
        const float ady = std::abs(dy);
        if (ady <= 0.0001f)
            continue;

        if (ady < kMinSpacingY) {
            // Plus ils sont proches, plus on pousse fort
            const float push = (kMinSpacingY - ady) / kMinSpacingY; // 0..1
            accum += (dy > 0.0f ? 1.0f : -1.0f) * push;
        }
    }

    return accum * kRepulseStrength;
}

void ShooterMovement(ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Motion>& mots,
    ecs::sparse_array<Enemy>& enemies,
    ecs::sparse_array<PlayerStat>& plys,
    int i,
    ecs::sparse_array<Health>& healths)
{
    Enemy& e = *enemies[i];
    if (!isShooterEnemy(e))
        return;

    Transform& t = *tarr[i];
    Motion& m = *mots[i];

    updateShooterHorizontalMove(t, m);

    const int targetIndex = findNearestPlayerIndexByY(t, tarr, mots, plys, healths);
    if (targetIndex == -1)
        return;

    updateShooterVerticalTracking(e, t, m, tarr[targetIndex]->y);
    m.forceY += computeShooterRepulsionY(static_cast<size_t>(i), t, tarr, enemies);
}

void TrackerMovement(Transform& t, Motion& m, Enemy& e) {
    if (e.type == EnemyType::Tracker) {
        m.velocityX = -200.0f;
    }
}

void VPatternMovement(Transform& t, Motion& m, Enemy& e) {
    if (e.type == EnemyType::VPattern) {
        if (t.y >= e.baseY + e.YVariation) {
            e.dir = -1;
        } else if (t.y <= e.baseY - e.YVariation) {
            e.dir = 1;
        }
        m.velocityY = 3000.0f * e.dir;
        m.velocityX = -1000.0f;
    }
}

void BasicBulletMovement(Bullet& b, Motion& m, bool friendly)
{
    int coef = friendly ? 1 : -1;
    m.velocityX = b.speed * coef;
}

// À améliorer, le tracking est infini
void TrackingBulletMovement(Transform& bulletT,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Motion>& mots,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Health>& healths,
    ecs::sparse_array<Bullet>& bullets,
    ecs::sparse_array<Tag>& tags,
    int i)
{
    const int targetIndex = findNearestPlayerIndexByY(bulletT, tarr, mots, plys, healths);
    if (targetIndex == -1)
        return;

    Motion& m = *mots[i];
    Bullet& b = *bullets[i];

    const float tx = tarr[targetIndex]->x;
    const float ty = tarr[targetIndex]->y;

    const float dx = tx - bulletT.x;
    const float dy = ty - bulletT.y;

    const float lenSq = dx * dx + dy * dy;
    if (lenSq < 0.0001f)
        return;

    const float len = std::sqrt(lenSq);
    const float nx = dx / len;
    const float ny = dy / len;

    // Vitesse constante vers la cible
    m.forceX = b.speed * nx;
    m.forceY = b.speed * ny;
}

void LaserMovement(Transform &lazerPos, Transform &shooterPos)
{
    lazerPos.x = shooterPos.x + 50.f;
    lazerPos.y = shooterPos.y;
}

void BulletMovement(Transform& bulletT,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Motion>& mots,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Health>& healths,
    ecs::sparse_array<Bullet>& bullets,
    ecs::sparse_array<Tag>& tags,
    int i, float dt)
{
    if (bullets[i]->bulletType == BulletType::Basic) {
        BasicBulletMovement(*bullets[i], *mots[i], tags[i]->id == TAG_PLAYER_BULLET);
    }
    if (bullets[i]->bulletType == BulletType::Tracking) {
        TrackingBulletMovement(bulletT, tarr, mots, plys, healths, bullets, tags, i);
    }
    if (bullets[i]->bulletType == BulletType::Laser) {
        if (tarr[i] && tarr[bullets[i]->shooter])
        LaserMovement(*tarr[i], *tarr[bullets[i]->shooter]);
    }
    bullets[i]->lifetime -= dt;
}

// Force: suit le joueur avec un effet "ressort" (aimant) + vitesse max
static void TrackingForceMovement(const float dt,
    const Transform& playerTransform,
    Transform& forceTransform,
    Motion& forceMotion,
    Force& force)
{
    (void)force;

    constexpr float kFollowStrength = 14.0f;   // plus grand => suit plus vite (1/s)
    constexpr float kMaxSpeed = 1200.0f;       // limite pour éviter des "teleports"
    constexpr float kStopDist = 1.5f;          // dead-zone

    const float targetX = playerTransform.x + force.kOffSetX;
    const float targetY = playerTransform.y + force.kOffSetY;

    const float dx = targetX - forceTransform.x;
    const float dy = targetY - forceTransform.y;

    const float distSq = dx * dx + dy * dy;
    if (distSq <= kStopDist * kStopDist) {
        // proche => amorti (évite jitter)
        forceMotion.velocityX *= 0.85f;
        forceMotion.velocityY *= 0.85f;
        return;
    }

    // "Aimant": vitesse désirée proportionnelle à la distance (ressort), clampée
    float desiredVx = dx * kFollowStrength;
    float desiredVy = dy * kFollowStrength;

    const float vSq = desiredVx * desiredVx + desiredVy * desiredVy;
    if (vSq > kMaxSpeed * kMaxSpeed) {
        const float v = std::sqrt(vSq);
        desiredVx = (desiredVx / v) * kMaxSpeed;
        desiredVy = (desiredVy / v) * kMaxSpeed;
    }

    // Steering indépendant du FPS
    const float alpha = std::clamp(10.0f * dt, 0.0f, 1.0f);
    forceMotion.velocityX = (1.0f - alpha) * forceMotion.velocityX + alpha * desiredVx;
    forceMotion.velocityY = (1.0f - alpha) * forceMotion.velocityY + alpha * desiredVy;
}

void ApplyRotation(Rotator& rotators,
    Transform& tarr,
    float dt, size_t i)
{
    tarr.rotation += static_cast<float>(rotators.rotationSpeed) * dt;
}

static void ForceMovement(ecs::World &w, const float dt,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Motion>& mots,
    ecs::sparse_array<Force>& forces,
    ecs::sparse_array<Rotator>& rotators,
    int i)
{
    if (!forces[i] || !tarr[i] || !mots[i])
        return;

    Force& f = *forces[i];
    Transform& ft = *tarr[i];
    Motion& fm = *mots[i];

    if (f.attachedTo == -2) {
        f.attachedTo = -1;
        return;
    }

    if (f.attachedTo == -1) {
        // Pas attachée: drift simple (à ajuster selon ton gameplay)
        fm.forceX = -200.0f;
        auto &rng = w.ctx().get<std::mt19937>();
        fm.forceY = static_cast<float>(rng() % 500 + 10);
        fm.forceY *= (rng() % 2 == 0) ? 1.0f : -1.0f;
        ApplyRotation(*rotators[i], *tarr[i], dt, static_cast<size_t>(i));
        return;
    }

    const size_t owner = static_cast<size_t>(f.attachedTo);
    if (owner >= tarr.size() || !tarr[owner])
        return;

    TrackingForceMovement(dt, *tarr[owner], ft, fm, f);
}

void MeteorMovement(ecs::World &w, Transform& t, Motion& m,
    ecs::sparse_array<Rotator>& rotators, int i, float dt) {
    m.forceX = -500.0f;
    if (!rotators[i])
        return;
    ApplyRotation(*rotators[i], t, dt, static_cast<size_t>(i));
    auto &tarr = w.registry.get_components<Transform>();
}

void MovementSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Motion>& mots,
    ecs::sparse_array<Enemy>& enemies,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Health>& healths,
    ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Bullet>& bullets,
    ecs::sparse_array<Rotator>& rotators,
    ecs::sparse_array<Force>& forces)
{
    auto &gs = w.ctx().get<rtype::GameState>();

    for (size_t i = 0; i < tarr.size(); ++i) {
        if (!tarr[i] || !mots[i] || !tags[i])
            continue;

        Transform& t = *tarr[i];
        Motion& m = *mots[i];

        if (tags[i]->id == TAG_ENEMY && gs.inGame) {
            if (!enemies[i] || !healths[i] || !healths[i]->alive)
                continue;
            VPatternMovement(t, m, *enemies[i]);
            TrackerMovement(t, m, *enemies[i]);
            ShooterMovement(tarr, mots, enemies, plys, static_cast<int>(i), healths);
        } else if (bullets[i] && (tags[i]->id == TAG_PLAYER_BULLET || tags[i]->id == TAG_ENEMY_BULLET)) {
            BulletMovement(t, tarr, mots, plys, healths, bullets, tags, static_cast<int>(i), dt);
        } else if (tags[i]->id == TAG_FORCE && gs.inGame) {
            ForceMovement(w, dt, tarr, mots, forces, rotators, static_cast<int>(i));
        } else if (tags[i]->id == TAG_METEOR) {
            MeteorMovement(w, t, m, rotators, i, dt);
        }
    }
}
