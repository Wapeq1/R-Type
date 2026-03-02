/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** ExistenceCheckSystem
*/

#include "ExistenceCheckSystem.hpp"
#include <cmath>

void DropForce(ecs::World &w, float x, float y)
{
    ecs::entity force = w.registry.spawn_entity();

    w.registry.emplace_component<Transform>(force, x, y, 0.f, 1.2f);
    w.registry.add_component(force, Motion{0.0f, 0.0f, 0.0f, 0.0f, 1000.0f, 1.0f});
    w.registry.emplace_component<Renderable>(force, true);
    w.registry.emplace_component<NetRendererID>(force, static_cast<uint16_t> (ecs::VisualAssetID::ForceID));
    w.registry.emplace_component<NetworkReplicated>(force,  w.newNetID(), 0XFFFFFF);
    auto& rect = ecs::AssetIDtoPath.at(ecs::VisualAssetID::ForceID).rect;
    w.registry.add_component(force, BoxCollider{
        static_cast<float>(rect.position.x),
        static_cast<float>(rect.position.y),
        static_cast<float>(rect.size.x),
        static_cast<float>(rect.size.y),
        std::unordered_set<int>{TAG_PLAYER}
    });
    w.registry.add_component(force, Health{false, true, 1, 1});
    w.registry.add_component(force, Tag{TAG_FORCE});

    auto &rng = w.ctx().get<std::mt19937>();
    std::uniform_int_distribution<int> rotSpeedDist(1, 4);
    std::uniform_int_distribution<int> rotSign(0, 1);

    const int baseSpeed = rotSpeedDist(rng);
    const int signedSpeed = (rotSign(rng) == 0) ? baseSpeed : -baseSpeed;
    w.registry.add_component(force, Rotator{signedSpeed});

    int dir = rng() % 10 + 5;
    int kOffX = rng() % 80 + 20;
    int kOffY = rng() % 70 + 10;

    dir = rng() % 2 == 0 ? dir : -dir;
    kOffX = rng() % 2 == 0 ? kOffX : -kOffX;
    kOffY = rng() % 2 == 0 ? kOffY : -kOffY;
    w.registry.add_component(force, Force{-1, kOffX, kOffY});
    w.registry.add_component(force, Weapon{3.0f, static_cast<float>(rng() % 3)});
}

static void ExplodeAttachedForces(ecs::World &w,
    size_t playerIdx,
    ecs::sparse_array<Force>& forces,
    ecs::sparse_array<Motion>& motions,
    ecs::sparse_array<Transform>& transforms)
{
    constexpr float kExplodeSpeed = 900.0f;     // vitesse d'éjection
    constexpr float kMinLen = 0.001f;

    auto &rng = w.ctx().get<std::mt19937>();

    for (size_t fIdx = 0; fIdx < forces.size(); ++fIdx) {
        if (!forces[fIdx])
            continue;

        Force& f = *forces[fIdx];
        if (f.attachedTo != static_cast<int>(playerIdx))
            continue;

        if (!motions[fIdx])
            continue;

        Motion& fm = *motions[fIdx];
        float kExplodeForceMul = (static_cast<float>(rng() % 100 + 50)) / 100.0f;

        // direction d'éjection: du joueur -> force
        float dx = static_cast<float>(f.kOffSetX);
        float dy = static_cast<float>(f.kOffSetY);

        if (transforms[playerIdx] && transforms[fIdx]) {
            dx = transforms[fIdx]->x - transforms[playerIdx]->x;
            dy = transforms[fIdx]->y - transforms[playerIdx]->y;
        }

        float len = std::sqrt(dx * dx + dy * dy);
        if (len < kMinLen) {
            dx = 1.0f;
            dy = 0.0f;
            len = 1.0f;
        }
        dx /= len;
        dy /= len;

        // Impulsion (velocity) + optionnel (force)
        fm.velocityX = dx * kExplodeSpeed;
        fm.velocityY = dy * kExplodeSpeed;
        fm.forceX = dx * (kExplodeSpeed * kExplodeForceMul);
        fm.forceY = dy * (kExplodeSpeed * kExplodeForceMul);

        // Etat: "explosée / détachée (post-mort)"
        f.attachedTo = -2;
    }
}

void HandlePlayerExistence(size_t i,
    Health& h, PlayerStat& p,
    ecs::sparse_array<Force>& forces,
    ecs::World& w)
{
    if (h.current > 0)
        return;

    h.alive = false;

    auto &motions = w.registry.get_components<Motion>();
    auto &transforms = w.registry.get_components<Transform>();

    ExplodeAttachedForces(w, i, forces, motions, transforms);
    p.laserOn = false;
}

static bool IsOutOfBounds(const Transform& t)
{
    const bool isXOutOfBounds = (t.x < -990.0f || t.x > 1500.0f);
    const bool isYOutOfBounds = (t.y < -600.0f || t.y > 600.0f);
    return isXOutOfBounds || isYOutOfBounds;
}

static bool IsOutOfBoundsPlayerBullet(const Transform& t)
{
    const bool isXOutOfBounds = (t.x < -980.0f || t.x > 980.0f);
    const bool isYOutOfBounds = (t.y < -570.0f || t.y > 570.0f);
    return isXOutOfBounds || isYOutOfBounds;
}

static void HandleBulletExistence(size_t i,
    ecs::World& w, Health& h,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Bullet>& bullets)
{
    if (!tarr[i])
        return;

    const bool isDead = (h.current <= 0 && h.alive == true);
    const bool isOob = IsOutOfBoundsPlayerBullet(*tarr[i]);
    const bool isExpired = (bullets[i] && (bullets[i]->lifetime <= 0));

    if (!isDead && !isOob && !isExpired)
        return;
    w.registry.kill_entity(w.registry.entity_from_index(i));
}

static uint32_t scoreForEnemy(const Enemy& enemy)
{
    switch (enemy.type) {
        case EnemyType::Boss1:
            return 1000;
        case EnemyType::Tracker:
            return 150;
        case EnemyType::Shooter:
        case EnemyType::VPattern:
            return 120;
        case EnemyType::Dummy:
        default:
            return 100;
    }
}

static void addScoreToPlayers(ecs::sparse_array<PlayerStat>& plys, uint32_t amount)
{
    if (amount == 0)
        return;
    for (size_t i = 0; i < plys.size(); ++i) {
        if (!plys[i])
            continue;
        plys[i]->score += amount;
    }
}

void ResetLevel(ecs::World& w)
{
    auto& tags = w.registry.get_components<Tag>();
    for (size_t i = 0; i < tags.size(); ++i) {
        if (!tags[i])
            continue;
        if (tags[i]->id == TAG_ENEMY || tags[i]->id == TAG_METEOR
            || tags[i]->id == TAG_ENEMY_BULLET || tags[i]->id == TAG_PLAYER_BULLET
            || tags[i]->id == TAG_FORCE)
            w.registry.kill_entity(w.registry.entity_from_index(i));
    }
    auto &state = w.ctx().get<BossSpawnState>();
    state.phase = 0;
    state.level++;
    std::cout << "Level reset to: " << state.level << std::endl;
}

static void HandleEnemyExistence(size_t i,
    ecs::World& w,
    Health& h,
    ecs::sparse_array<Transform>& tarr,
    std::mt19937& rng,
    ecs::sparse_array<PlayerStat>& plys,
    const Enemy& enemy)
{
    if (!tarr[i])
        return;

    const bool isDead = (h.current <= 0 && h.alive == true);
    const bool isOob = IsOutOfBounds(*tarr[i]);

    if (!isDead && !isOob)
        return;

    auto &bosses = w.registry.get_components<Boss>();

    if (bosses[i]) {
        auto &gs = w.ctx().get<rtype::GameState>();
        gs.inGame = false;
        gs.inLevelTransition = true;
        ResetLevel(w);
    }

    // IMPORTANT: on sauvegarde la position AVANT kill_entity()
    const float x = tarr[i]->x;
    const float y = tarr[i]->y;

    w.registry.kill_entity(w.registry.entity_from_index(i));

    if (isDead) {
        addScoreToPlayers(plys, scoreForEnemy(enemy));
    }

    // Ton ancien code revient à: drop si mort (rng()%100 < 100 est toujours true)
    if (isDead && (rng() % 100 < 10)) {
        DropForce(w, x, y);
    }
}

static void SpawnSmallMeteorsAt(ecs::World& w, float x, float y, std::mt19937& rng)
{
    std::uniform_real_distribution<float> offX(-40.0f, 40.0f);
    std::uniform_real_distribution<float> offY(-40.0f, 40.0f);
    std::uniform_real_distribution<float> rotation(0.0f, 360.0f);
    std::uniform_int_distribution<int> rotSpeedDist(5, 20);
    std::uniform_int_distribution<int> rotSign(0, 1);

    constexpr int kCount = 3;
    constexpr int kScale = 2.0f;
    constexpr int kHealth = 250.0f;

    for (int i = 0; i < kCount; ++i) {
        ecs::entity e = w.registry.spawn_entity();

        const float sx = x + offX(rng);
        const float sy = y + offY(rng);

        const auto vid = ecs::VisualAssetID::Meteor2;

        w.registry.add_component(e, Transform{sx, sy, rotation(rng), kScale});
        w.registry.add_component(e, Motion{0.0f, 0.0f, 0.0f, 0.0f, 1000.0f, 1.0f});
        w.registry.add_component(e, Renderable{true});
        w.registry.add_component(e, NetRendererID{static_cast<uint16_t>(vid)});
        w.registry.add_component(e, NetworkReplicated{w.newNetID(), 0XFFFFFF});

        const auto& rect = ecs::AssetIDtoPath.at(vid).rect;
        w.registry.add_component(e, BoxCollider{
            static_cast<float>(rect.position.x),
            static_cast<float>(rect.position.y),
            static_cast<float>(rect.size.x),
            static_cast<float>(rect.size.y),
            std::unordered_set<int>{TAG_PLAYER, TAG_PLAYER_BULLET, TAG_METEOR}
        });

        w.registry.add_component(e, Health{false, true, kHealth, kHealth});
        w.registry.add_component(e, Tag{TAG_METEOR});
        w.registry.add_component(e, Damage{20});

        const int baseSpeed = rotSpeedDist(rng);
        const int signedSpeed = (rotSign(rng) == 0) ? baseSpeed : -baseSpeed;
        w.registry.add_component(e, Rotator{signedSpeed});
    }
}

void HandleMeteorExistence(size_t i,
    ecs::World& w, Health& h,
    ecs::sparse_array<Transform>& tarr,
    std::mt19937& rng)
{
    if (!tarr[i])
        return;

    const bool isDead = (h.current <= 0 && h.alive == true);
    const bool isOob = IsOutOfBounds(*tarr[i]);

    if (!isDead && !isOob)
        return;

    const float x = tarr[i]->x;
    const float y = tarr[i]->y;

    // Spawn des petites seulement si la grosse est détruite (pas out-of-bounds)
    if (isDead) {
        auto& renderIds = w.registry.get_components<NetRendererID>();
        const bool isBigMeteor = (renderIds[i] &&
            renderIds[i]->id == static_cast<uint16_t>(ecs::VisualAssetID::Meteor1));

        if (isBigMeteor) {
            SpawnSmallMeteorsAt(w, x, y, rng);
        }
    }

    w.registry.kill_entity(w.registry.entity_from_index(i));
}

void HandleNonPlayerExistence(size_t i,
    ecs::World& w, Health& h,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Enemy>& enemies,
    ecs::sparse_array<Bullet>& bullets,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Tag>& tags)
{
    auto& rng = w.ctx().get<std::mt19937>();

    if (enemies[i] && tags[i] &&
        tags[i]->id == TAG_ENEMY) {
        HandleEnemyExistence(i, w, h, tarr, rng, plys, *enemies[i]);
        return;
    }
    if (bullets[i] && tags[i] &&
        (tags[i]->id == TAG_PLAYER_BULLET || tags[i]->id == TAG_ENEMY_BULLET)) {
        HandleBulletExistence(i, w, h, tarr, bullets);
        return;
    }
    if (tags[i] && tags[i]->id == TAG_METEOR) {
        HandleMeteorExistence(i, w, h, tarr, rng);
        return;
    }
}

void ExistenceCheckSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Health>& healths,
    ecs::sparse_array<Enemy>& enemies,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Transform>& tarr,
    ecs::sparse_array<Bullet>& bullets,
    ecs::sparse_array<Force>& forces,
    ecs::sparse_array<Tag>& tags)
{

    for (size_t i = 0; i < healths.size(); ++i) {
        if (!healths[i] || !healths[i]->alive || healths[i]->invincible)
            continue;

        Health& h = *healths[i];

        if (plys[i]) {
            plys[i]->sinceLastHeartbeat += dt;
            HandlePlayerExistence(i, h, *plys[i], forces, w);
        } else {
            HandleNonPlayerExistence(i, w, h, tarr, enemies, bullets, plys, tags);
        }
    }
}

void HearbeatReceiverSystem(ecs::World &w, const float dt, ecs::sparse_array<PlayerStat>& plys)
{
    auto& inbox = w.networkInbox();

    while (auto opt = inbox.queues[rtype::MSG_HEARTBEAT].pop()) {
        auto &msg = *opt;

        for (size_t i = 0; i < plys.size(); ++i) {
            if (!plys[i] || plys[i]->ownedBy != msg.playerId)
                continue;

            plys[i]->sinceLastHeartbeat = 0.f;
        }

    }
}
