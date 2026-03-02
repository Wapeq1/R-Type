/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** ShootingSystem
*/

#include "ShootingSystem.hpp"
#include <unordered_set>
#include <unordered_map>
#include <vector>
#include <utility>
#include <array>

struct BulletSpawn
{
    bool friendly = true;
    BulletType type = BulletType::Basic;
    float scale = 1.0f;
    int speed = 1000;
    int lifetime = 150;
    int damage = 100;
    size_t shooter = 0;
};

static ecs::VisualAssetID bulletVisual(const BulletSpawn& s)
{
    return s.friendly ? ecs::VisualAssetID::AllyBullet : ecs::VisualAssetID::EnemyBullet;
}

static int bulletTag(const BulletSpawn& s)
{
    return s.friendly ? TAG_PLAYER_BULLET : TAG_ENEMY_BULLET;
}

static std::unordered_set<int> bulletHitLayers(const BulletSpawn& s)
{
    return s.friendly
        ? std::unordered_set<int>{TAG_ENEMY, TAG_METEOR, TAG_PLAYER}
        : std::unordered_set<int>{TAG_PLAYER};
}

static void CreateLaser(
    ecs::World& w,
    float x,
    float y,
    bool friendly,
    size_t shooter
) {
    const ecs::entity laser = w.registry.spawn_entity();

    constexpr float LASER_LENGTH = 2000.f;
    constexpr float LASER_HEIGHT = 20.f;

    w.registry.add_component(laser, Transform{
        x,
        y,
        0.f,
        1.f
    });

    // No movement
    w.registry.add_component(laser, Motion{
        0.f, 0.f, 0.f, 0.f, 0.f, 0.f
    });

    w.registry.add_component(laser, Renderable{true});

    // You may want a specific visual later
    w.registry.add_component(laser, NetRendererID{
        static_cast<uint16_t>(ecs::VisualAssetID::EnemyBullet)
    });

    w.registry.add_component(laser, NetworkReplicated{
        w.newNetID(), 0XFFFFFF
    });

    w.registry.add_component(laser, BoxCollider{
        0.f,
        LASER_HEIGHT / 2.f,
        LASER_LENGTH,
        LASER_HEIGHT,
        friendly
            ? std::unordered_set<int>{TAG_ENEMY, TAG_METEOR}
            : std::unordered_set<int>{TAG_PLAYER}
    });

    // IMPORTANT: laser must NOT die on hit
    w.registry.add_component(laser, Health{
        false,   // invincible
        true,
        1,
        1
    });

    w.registry.add_component(laser, Tag{
        friendly ? TAG_PLAYER_BULLET : TAG_ENEMY_BULLET
    });

    w.registry.add_component(laser, Damage{4});

    w.registry.add_component(laser, Bullet{
        0,          // speed
        300,        // 5 seconds at 60 ticks
        BulletType::Laser,
        shooter
    });
}


static void CreateBullet(ecs::World &w, float x, float y, const BulletSpawn& s)
{
    const ecs::entity bullet = w.registry.spawn_entity();
    const ecs::VisualAssetID vid = bulletVisual(s);

    w.registry.add_component(bullet, Transform{x, y, 0.f, s.scale});
    w.registry.add_component(bullet, Motion{0.0f, 0.0f, 0.0f, 0.0f, 1000.0f, 1.0f});
    w.registry.add_component(bullet, Renderable{true});
    w.registry.add_component(bullet, NetRendererID{static_cast<uint16_t>(vid)});
    w.registry.add_component(bullet, NetworkReplicated{w.newNetID(), 0XFFFFFF});

    const auto& rect = ecs::AssetIDtoPath.at(vid).rect;
    w.registry.add_component(bullet, BoxCollider{
        static_cast<float>(rect.position.x),
        static_cast<float>(rect.position.y),
        static_cast<float>(rect.size.x),
        static_cast<float>(rect.size.y),
        bulletHitLayers(s)
    });

    w.registry.add_component(bullet, Health{false, true, 1, 1});
    w.registry.add_component(bullet, Tag{bulletTag(s)});
    w.registry.add_component(bullet, Damage{s.damage});
    w.registry.add_component(bullet, Bullet{s.speed, s.lifetime, s.type, s.shooter});
}

static bool isCastorBoss(const Enemy* enemy, const Boss* boss)
{
    return enemy && boss
        && enemy->type == EnemyType::Boss1
        && boss->name == "Castor";
}

static void spawnCastorTrackingBulletsPhase2(ecs::World &w, const Transform& transform, const Boss& /*boss*/, size_t shooter)
{
    BulletSpawn spawn{
        .friendly = false,
        .type = BulletType::Tracking,
        .scale = .7f,
        .speed = 500,
        .lifetime = 1000,
        .damage = 30,
        .shooter = shooter
    };

    constexpr float kPhase2MouthOffsetX = 0.0f;
    constexpr float kPhase2MouthOffsetY = 0.0f;

    for (size_t i = 0; i < 5; i++) {
        CreateBullet(w,
            transform.x + kPhase2MouthOffsetX,
            transform.y + kPhase2MouthOffsetY + (static_cast<float>(i) - 2.0f) * 30.f,
            spawn);
    }
}

static void spawnCastorTrackingBulletsPhase1(ecs::World &w, const Transform& transform, const Boss& /*boss*/, size_t shooter)
{
    BulletSpawn spawn{
        .friendly = false,
        .type = BulletType::Tracking,
        .scale = 3.f,
        .speed = 320,
        .lifetime = 600,
        .damage = 100,
        .shooter = shooter
    };

    constexpr float kPhase1BehindOffsetX = -200.0f;
    constexpr float kPhase1BehindOffsetY = -100.0f;

    CreateBullet(w,
        transform.x + kPhase1BehindOffsetX,
        transform.y + kPhase1BehindOffsetY,
        spawn);
}

static void spawnCastorTrackingBullets(ecs::World &w, const Transform& transform, const Boss& boss, size_t shooter)
{
    if (boss.phase >= 2) {
        spawnCastorTrackingBulletsPhase2(w, transform, boss, shooter);
        return;
    }
    if (boss.phase >= 1) {
        spawnCastorTrackingBulletsPhase1(w, transform, boss, shooter);
        return;
    }
}

struct BulletPattern
{
    BulletSpawn spawn;
    std::vector<std::pair<float, float>> offsets; // (dx, dy) depuis Transform
};

static int patternKey(int tagId, int enemyType)
{
    // enemyType utilisé uniquement si tagId == TAG_ENEMY
    return (tagId << 16) ^ (enemyType & 0xFFFF);
}

static const std::unordered_map<int, BulletPattern>& bulletPatterns()
{
    // Centralise toutes les configs dans un "dictionnaire"
    static const std::unordered_map<int, BulletPattern> kPatterns = {
        { patternKey(TAG_PLAYER, 0),
            BulletPattern{
                BulletSpawn{
                    .friendly = true,
                    .type = BulletType::Basic,
                    .scale = 1.0f,
                    .speed = 1000,
                    .lifetime = 150,
                    .damage = 100
                },
                { {50.f, 0.f} }
            }
        },
        { patternKey(TAG_ENEMY, static_cast<int>(EnemyType::Shooter)),
            BulletPattern{
                BulletSpawn{
                    .friendly = false,
                    .type = BulletType::Basic,
                    .scale = 1.0f,
                    .speed = 800,
                    .lifetime = 150,
                    .damage = 100
                },
                { {-20.f, 0.f} }
            }
        },
        { patternKey(TAG_ENEMY, static_cast<int>(EnemyType::Tracker)),
            BulletPattern{
                BulletSpawn{
                    .friendly = false,
                    .type = BulletType::Tracking,
                    .scale = 0.5f,
                    .speed = 400,
                    .lifetime = 600,
                    .damage = 70
                },
                { {+25.f, -50.f}, {-25.f, -50.f} }
            }
        },
        { patternKey(TAG_ENEMY, static_cast<int>(EnemyType::Boss1)),
            BulletPattern{
                BulletSpawn{
                    .friendly = false,
                    .type = BulletType::Tracking,
                    .scale = 0.6f,
                    .speed = 550,
                    .lifetime = 1000,
                    .damage = 100
                },
                {
                    {-40.f, -180.f},
                    {-40.f, -120.f},
                    {-40.f, -60.f},
                    {-40.f, 0.f},
                    {-40.f, 60.f},
                    {-40.f, 120.f},
                    {-40.f, 180.f}
                }
            }
        },
        { patternKey(TAG_FORCE, 0),
            BulletPattern{
                BulletSpawn{
                    .friendly = true,
                    .type = BulletType::Basic,
                    .scale = 0.5f,
                    .speed = 1500,
                    .lifetime = 150,
                    .damage = 100
                },
                { {0.f, 0.f} }
            }
        }
    };
    return kPatterns;
}

static const BulletPattern* getPatternForEntity(int tagId, const Enemy* enemy)
{
    const int enemyType = (tagId == TAG_ENEMY && enemy)
        ? static_cast<int>(enemy->type) : 0;

    const auto& dict = bulletPatterns();
    const auto it = dict.find(patternKey(tagId, enemyType));
    if (it == dict.end())
        return nullptr;
    return &it->second;
}

void ShootFilter(ecs::World &w, const float dt,
    ecs::sparse_array<Transform>& transforms,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Enemy>& enemys,
    ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Force>& forces,
    ecs::sparse_array<Boss>& bosses,
    Weapon& weapon, size_t i)
{
    Transform& transform = *transforms[i];
    Tag& tag = *tags[i];

    if (plys[i] && tag.id == TAG_PLAYER && weapon.type == WeaponType::Laser) {
        if (weapon.laserShootStarted == true) {
            weapon.shootLaserTime += dt;
            if (weapon.shootLaserTime > weapon.shootLaserTimeNeeded) {
                weapon.laserShootStarted = false;
                plys[i]->laserOn = false;
                weapon.shootLaserTime = 0.f;
                weapon.timeSinceLastShot = 0.f;
            }
        } else if (w.npt().wasPressed(plys[i]->ownedBy, ecs::KeyCode::Key_Space)) {
            weapon.laserLoadStarted = true;
            plys[i]->laserOn = true;
        } else if (w.npt().isHeld(plys[i]->ownedBy, ecs::KeyCode::Key_Space) && weapon.laserLoadStarted) {
            weapon.loadLaserTime += dt;
            if (weapon.loadLaserTime > weapon.loadLaserTimeNeeded) {
                CreateLaser(w, transform.x + 50.f, transform.y, true, i);
                weapon.laserLoadStarted = false;
                weapon.laserShootStarted = true;
                weapon.loadLaserTime = 0.f;
            }
        } else if (w.npt().wasReleased(plys[i]->ownedBy, ecs::KeyCode::Key_Space)) {
            weapon.loadLaserTime = 0.f;
            weapon.laserLoadStarted = false;
            plys[i]->laserOn = false;
        }
        return;
    }

    if (tag.id == TAG_PLAYER) {
        if (!plys[i] || !w.npt().wasPressed(plys[i]->ownedBy, ecs::KeyCode::Key_Space))
            return;
    } else if (tag.id == TAG_ENEMY) {
        if (!enemys[i])
            return;
    }
    if (forces[i] && forces[i]->attachedTo < 0)
        return;

    const Enemy* enemyPtr = enemys[i] ? &(*enemys[i]) : nullptr;
    const Boss* bossPtr = bosses[i] ? &(*bosses[i]) : nullptr;
    if (tag.id == TAG_ENEMY && isCastorBoss(enemyPtr, bossPtr)) {
        spawnCastorTrackingBullets(w, transform, *bossPtr, i);
        weapon.timeSinceLastShot = 0.0f;
        return;
    }

    const BulletPattern* pattern = getPatternForEntity(tag.id, enemyPtr);
    if (!pattern)
        return;

    for (const auto& [dx, dy] : pattern->offsets) {
        BulletSpawn spawn = pattern->spawn;
        spawn.shooter = i;
        CreateBullet(w, transform.x + dx, transform.y + dy, spawn);
    }

    weapon.timeSinceLastShot = 0.0f;
}

void ShootingSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Transform>& transforms,
    ecs::sparse_array<PlayerStat>& plys,
    ecs::sparse_array<Enemy>& enemys,
    ecs::sparse_array<Tag>& tags,
    ecs::sparse_array<Health>& healths,
    ecs::sparse_array<Weapon>& weapons,
    ecs::sparse_array<Force>& forces,
    ecs::sparse_array<Boss>& bosses)
{
    for (size_t i = 0; i < weapons.size(); ++i) {
        if (!weapons[i] || !transforms[i] || !tags[i] || !healths[i] || !healths[i]->alive)
            continue;

        Weapon& weapon = *weapons[i];
        if (weapon.timeSinceLastShot >= weapon.fireRate) {
            ShootFilter(w, dt, transforms, plys, enemys, tags, forces, bosses, weapon, i);
        } else {
            weapon.timeSinceLastShot += dt;
        }
    }
}
