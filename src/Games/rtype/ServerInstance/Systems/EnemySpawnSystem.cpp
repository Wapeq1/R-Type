/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** EnemySpawnSystem
*/

#include "EnemySpawnSystem.hpp"
#include <random>
#include <cmath>
#include <cstdint>
#include <algorithm>

void SpawnVPattern(ecs::World &w, std::mt19937& rng)
{
    const float x = 1100.0f;

    std::uniform_int_distribution<int> yDist(-200, 700);      // ajuste si tu veux
    std::uniform_int_distribution<int> countDist(3, 5);
    std::uniform_int_distribution<int> yVariation(200, 500);      // ajuste si tu veux

    const float y = static_cast<float>(yDist(rng));
    const float yVariationValue = static_cast<float>(yVariation(rng));
    const int count = countDist(rng);

    for (int i = 0; i < count; ++i) {
        ecs::entity enemy = w.registry.spawn_entity();

        w.registry.add_component(enemy, Transform{(x + (i * 80.0f)), (y + (i * 80.0f)), 0.f, 3.f});
        w.registry.add_component(enemy, Motion{0.0f, 0.0f, 0.0f, 0.0f, 1000.0f, 1.0f});
        w.registry.add_component(enemy, Renderable{true});
        w.registry.add_component(enemy, NetRendererID{static_cast<uint16_t>(ecs::VisualAssetID::EnemyBasic)});
        w.registry.add_component(enemy, NetworkReplicated{w.newNetID(), 0XFFFFFF});
        w.registry.add_component(enemy, Enemy{EnemyType::VPattern, static_cast<int>(yVariationValue), static_cast<int>(y), -1});

        auto& rect = ecs::AssetIDtoPath.at(ecs::VisualAssetID::EnemyBasic).rect;
        w.registry.add_component(enemy, BoxCollider{
            static_cast<float>(rect.position.x),
            static_cast<float>(rect.position.y),
            static_cast<float>(rect.size.x),
            static_cast<float>(rect.size.y),
            std::unordered_set<int>{TAG_PLAYER, TAG_PLAYER_BULLET}
        });

        w.registry.add_component(enemy, Health{false, true, 50, 50});
        w.registry.add_component(enemy, Tag{TAG_ENEMY});
        w.registry.add_component(enemy, Damage{100});
    }
}

static float lerpFloat(float a, float b, float t)
{
    return a + (b - a) * t;
}

static float fade(float t)
{
    // fade 6t^5 - 15t^4 + 10t^3
    return t * t * t * (t * (t * 6.f - 15.f) + 10.f);
}

static std::uint32_t hash32(std::uint32_t x)
{
    x ^= x >> 16;
    x *= 0x7feb352d;
    x ^= x >> 15;
    x *= 0x846ca68b;
    x ^= x >> 16;
    return x;
}

static float grad1(std::uint32_t h)
{
    // gradient en 1D: -1 ou +1
    return (h & 1u) ? 1.0f : -1.0f;
}

static float perlin1D(float x, std::uint32_t seed)
{
    const int x0 = static_cast<int>(std::floor(x));
    const int x1 = x0 + 1;

    const float tx = x - static_cast<float>(x0);

    const std::uint32_t h0 = hash32(static_cast<std::uint32_t>(x0) ^ seed);
    const std::uint32_t h1 = hash32(static_cast<std::uint32_t>(x1) ^ seed);

    const float g0 = grad1(h0);
    const float g1 = grad1(h1);

    const float d0 = g0 * tx;
    const float d1 = g1 * (tx - 1.0f);

    const float u = fade(tx);
    return lerpFloat(d0, d1, u); // approx [-1; +1]
}

void SpawnMeteors(ecs::World &w, std::mt19937& rng)
{
    std::uniform_int_distribution<int> yDist(-540, 540);
    std::uniform_int_distribution<int> countDist(6, 10);
    std::uniform_int_distribution<int> meteorPick(0, 1);
    std::uniform_int_distribution<int> rotSpeedDist(5, 20);
    std::uniform_int_distribution<int> rotSign(0, 1);
    std::uniform_int_distribution<int> yJitterDist(-120, 120); // dispersion locale (réduite)

    const float baseY = static_cast<float>(yDist(rng));
    const int count = countDist(rng);
    const int x = 1100;

    // "Champ" : bruit doux et étalé
    const float spacing = 80.0f;      // écart entre astéroïdes
    const float amplitude = 220.0f;   // amplitude verticale du bruit (réduite)
    const float frequency = 0.02f;    // fréquence du bruit (plus petit = plus doux)

    const std::uint32_t seed = static_cast<std::uint32_t>(rng());

    for (int i = 0; i < count; ++i) {
        ecs::entity enemy = w.registry.spawn_entity();

        const float xPos = (x + (i * spacing));
        const float noise = perlin1D(xPos * frequency, seed);
        const float yJitter = static_cast<float>(yJitterDist(rng));
        float yPos = baseY + noise * amplitude + yJitter;

        // Clamp Y dans l'écran
        if (yPos > 540.0f) yPos = 540.0f;
        if (yPos < -540.0f) yPos = -540.0f;

        const ecs::VisualAssetID vid =
            (meteorPick(rng) == 0) ? ecs::VisualAssetID::Meteor1
                                     : ecs::VisualAssetID::Meteor2;

        w.registry.add_component(enemy, Transform{xPos, yPos, 0.f, 3.f});
        w.registry.add_component(enemy, Motion{0.0f, 0.0f, 0.0f, 0.0f, 1000.0f, 1.0f});
        w.registry.add_component(enemy, Renderable{true});
        w.registry.add_component(enemy, NetRendererID{static_cast<uint16_t>(vid)});
        w.registry.add_component(enemy, NetworkReplicated{w.newNetID(), 0XFFFFFF});

        const auto& rect = ecs::AssetIDtoPath.at(vid).rect;
        w.registry.add_component(enemy, BoxCollider{
            static_cast<float>(rect.position.x),
            static_cast<float>(rect.position.y),
            static_cast<float>(rect.size.x),
            static_cast<float>(rect.size.y),
            std::unordered_set<int>{TAG_PLAYER, TAG_PLAYER_BULLET, TAG_METEOR}
        });

        const int health = (meteorPick(rng) == 0) ? 500.0f : 250.0f;

        w.registry.add_component(enemy, Health{false, true, health, health});
        w.registry.add_component(enemy, Tag{TAG_METEOR});
        w.registry.add_component(enemy, Damage{20});

        const int baseSpeed = rotSpeedDist(rng);
        const int signedSpeed = (rotSign(rng) == 0) ? baseSpeed : -baseSpeed;
        w.registry.add_component(enemy, Rotator{signedSpeed});
    }
}

void SpawnShooters(ecs::World &w, std::mt19937& rng)
{
    const float x = 1100.0f;

    std::uniform_int_distribution<int> yDist(-540, 540);
    std::uniform_int_distribution<int> countDist(2, 3);

    const float y = static_cast<float>(yDist(rng));
    const int count = countDist(rng);

    for (int i = 0; i < count; ++i) {
        ecs::entity enemy = w.registry.spawn_entity();

        w.registry.add_component(enemy, Transform{(x + (i * 10.0f)), (y + (i * 80.0f)), 0.f, 3.f});
        w.registry.add_component(enemy, Motion{0.0f, 0.0f, 0.0f, 0.0f, 1000.0f, 1.0f});
        w.registry.add_component(enemy, Renderable{true});
        w.registry.add_component(enemy, NetRendererID{static_cast<uint16_t>(ecs::VisualAssetID::EnemyBasic)});
        w.registry.add_component(enemy, NetworkReplicated{w.newNetID(), 0XFFFFFF});
        w.registry.add_component(enemy, Enemy{EnemyType::Shooter, 200, 0, 0});

        auto& rect = ecs::AssetIDtoPath.at(ecs::VisualAssetID::EnemyBasic).rect;
        w.registry.add_component(enemy, BoxCollider{
            static_cast<float>(rect.position.x),
            static_cast<float>(rect.position.y),
            static_cast<float>(rect.size.x),
            static_cast<float>(rect.size.y),
            std::unordered_set<int>{TAG_PLAYER, TAG_PLAYER_BULLET}
        });

        w.registry.add_component(enemy, Health{false, true, 50, 50});
        w.registry.add_component(enemy, Tag{TAG_ENEMY});
        w.registry.add_component(enemy, Damage{100});
        w.registry.add_component(enemy, Weapon{1.2f, 0.0f});
    }
}

void SpawnTrackers(ecs::World &w, std::mt19937& rng)
{
    const float x = 1100.0f;

    std::uniform_int_distribution<int> countDist(1, 2);

    const float y = 490.0f;
    const int count = countDist(rng);

    for (int i = 0; i < count; ++i) {
        ecs::entity enemy = w.registry.spawn_entity();

        w.registry.add_component(enemy, Transform{(x + (i * 100.0f)), y, 0.f, 3.f});
        w.registry.add_component(enemy, Motion{0.0f, 0.0f, 0.0f, 0.0f, 1000.0f, 1.0f});
        w.registry.add_component(enemy, Renderable{true});
        w.registry.add_component(enemy, NetRendererID{static_cast<uint16_t>(ecs::VisualAssetID::Tracker)});
        w.registry.add_component(enemy, NetworkReplicated{w.newNetID(), 0XFFFFFF});
        w.registry.add_component(enemy, Enemy{EnemyType::Tracker, 0, static_cast<int>(y), 0});

        auto& rect = ecs::AssetIDtoPath.at(ecs::VisualAssetID::Tracker).rect;
        w.registry.add_component(enemy, BoxCollider{
            static_cast<float>(rect.position.x),
            static_cast<float>(rect.position.y),
            static_cast<float>(rect.size.x),
            static_cast<float>(rect.size.y),
            std::unordered_set<int>{TAG_PLAYER, TAG_PLAYER_BULLET}
        });

        w.registry.add_component(enemy, Health{false, true, 300, 100});
        w.registry.add_component(enemy, Tag{TAG_ENEMY});
        w.registry.add_component(enemy, Damage{100});
        w.registry.add_component(enemy, Weapon{4.0f, 0.0f});
    }
}

uint32_t getMaxScore(ecs::sparse_array<PlayerStat>& plys)
{
    uint32_t maxScore = 0;
    for (size_t i = 0; i < plys.size(); ++i) {
        if (!plys[i])
            continue;
        if (plys[i]->score > maxScore)
            maxScore = plys[i]->score;
    }
    return maxScore;
}

void spawnMorgot(ecs::World& world)
{
    ecs::entity boss = world.registry.spawn_entity();

    const float spawnY = 0.0f;
    const float scale = 3.0f;
    const int bossHp = 7000;
    const int bossDamage = 150;
    const float frameWidth = 259.0f;
    const float frameHeight = 141.0f;
    constexpr float viewHalfWidth = 960.0f;
    constexpr float edgeInset = 200.0f;

    const auto& rect = ecs::AssetIDtoPath.at(ecs::VisualAssetID::Morgot).rect;
    const float spawnX = 1200.f;

    world.registry.emplace_component<Transform>(boss, spawnX, spawnY, -90.f, scale);
    world.registry.emplace_component<Renderable>(boss, true);
    world.registry.emplace_component<Motion>(boss, 0.0f, 0.0f, 0.0f, 0.0f, 1000.0f, 1.0f);
    world.registry.emplace_component<NetRendererID>(
        boss,
        static_cast<uint16_t>(ecs::VisualAssetID::Morgot)
    );
    world.registry.emplace_component<NetworkReplicated>(boss, world.newNetID(), 0XFFFFFF);
    world.registry.emplace_component<Enemy>(boss, EnemyType::Boss1, 200, 0, 1);
    world.registry.emplace_component<Health>(boss, false, true, bossHp, bossHp);
    world.registry.emplace_component<Tag>(boss, TAG_ENEMY);
    world.registry.emplace_component<Damage>(boss, bossDamage);
    world.registry.emplace_component<Weapon>(boss, 1.5f, 0.0f);
    const float colliderX = -(frameWidth * 0.5f);
    const float colliderY = -(frameHeight * 0.5f);
    world.registry.emplace_component<BoxCollider>(
        boss,
        colliderX,
        colliderY,
        frameWidth,
        frameHeight,
        std::unordered_set<int>{TAG_PLAYER, TAG_PLAYER_BULLET}
    );

    auto& bossComp = world.registry.emplace_component<Boss>(boss);
    bossComp->name = "Morgot";
    bossComp->targetX = 800.f;
    std::cout << "[RTypeServerGame] Spawned boss Morgot" << std::endl;
}

void spawnCastor(ecs::World& world)
{
    ecs::entity boss = world.registry.spawn_entity();

    const float spawnY = 0.0f;
    const float scale = 3.0f;
    const int bossHp = 15000;
    const int bossDamage = 150;
    const float frameWidth = 260.0f;
    const float frameHeight = 200.0f;
    constexpr float viewHalfWidth = 960.0f;

    const float spawnX = 1300;

    world.registry.emplace_component<Transform>(boss, spawnX, spawnY, 0.f, scale);
    world.registry.emplace_component<Renderable>(boss, true);
    world.registry.emplace_component<Motion>(boss, 0.0f, 0.0f, 0.0f, 0.0f, 1000.0f, 1.0f);
    world.registry.emplace_component<NetRendererID>(
        boss,
        static_cast<uint16_t>(ecs::VisualAssetID::Castor)
    );
    world.registry.emplace_component<NetworkReplicated>(boss, world.newNetID(), 0XFFFFFF);
    world.registry.emplace_component<Enemy>(boss, EnemyType::Boss1, 200, 0, 1);
    world.registry.emplace_component<Health>(boss, false, true, bossHp, bossHp);
    world.registry.emplace_component<Tag>(boss, TAG_ENEMY);
    world.registry.emplace_component<Damage>(boss, bossDamage);
    world.registry.emplace_component<Weapon>(boss, 3.f, 0.0f);
    const float colliderX = -(frameWidth * 0.5f) + 150.0f;
    const float colliderY = -(frameHeight * 0.5f) - 150.0f;
    world.registry.emplace_component<BoxCollider>(
        boss,
        colliderX,
        colliderY,
        frameWidth,
        frameHeight,
        std::unordered_set<int>{TAG_PLAYER, TAG_PLAYER_BULLET}
    );

    auto& bossComp = world.registry.emplace_component<Boss>(boss);
    bossComp->name = "Castor";
}

void BossSpawnSystem(ecs::World &w, ecs::sparse_array<PlayerStat>& plys,
    BossSpawnState& state)
{
    const uint32_t score = getMaxScore(plys);

    if (state.phase < 15) return;
    if (!state.morgotSpawned && score >= 0 && state.level == 1) {
        spawnMorgot(w);
        state.morgotSpawned = true;
    }
    if (!state.castorSpawned && score >= 0 && state.level == 2) {
        spawnCastor(w);
        state.castorSpawned = true;
    }
}

using SpawnFn = void(*)(ecs::World&, std::mt19937&);

static float GetDifficulty(int phase)
{
    const int p = std::max(0, phase - 3); // début très facile
    return std::pow(1.15f, static_cast<float>(p));
}

static void SpawnDiverseWave(ecs::World& w, std::mt19937& rng, int phase)
{
    static const SpawnFn kPool[] = {
        SpawnVPattern,
        SpawnShooters,
        SpawnTrackers
    };

    const float difficulty = GetDifficulty(phase);

    const int minGroups = std::clamp(static_cast<int>(1 + difficulty * 0.3f), 1, 3);
    const int maxGroups = std::clamp(static_cast<int>(1 + difficulty * 0.6f), 2, 6);
    std::uniform_int_distribution<int> groupsDist(minGroups, maxGroups);
    std::uniform_int_distribution<int> pick(0, static_cast<int>(std::size(kPool)) - 1);

    const int groups = groupsDist(rng);
    for (int g = 0; g < groups; ++g) {
        kPool[pick(rng)](w, rng);
    }

    if (phase >= 12 && (rng() % 100) < static_cast<int>(10 + difficulty * 2.0f)) {
        SpawnTrackers(w, rng);
    }
    if (phase >= 20 && (rng() % 100) < static_cast<int>(10 + difficulty * 2.5f)) {
        SpawnShooters(w, rng);
    }
}

static float GetMeteorInterval(int phase)
{
    const float difficulty = GetDifficulty(phase);
    const float base = 9.0f; // très lent au début
    const float interval = base / difficulty;
    return std::max(1.8f, interval);
}

void EnemySpawnSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Chrono>& chronos,
    ecs::sparse_array<PlayerStat>& plys)
{
    auto &gs = w.ctx().get<rtype::GameState>();
    if (!gs.inGame)
        return;

    std::mt19937& rng = w.ctx().get<std::mt19937>();

    // Météores hors vagues
    static float meteorElapsed = 0.0f;
    meteorElapsed += dt;

    for (size_t i = 0; i < chronos.size(); ++i) {
        if (!chronos[i])
            continue;

        Chrono& chrono = *chronos[i];
        chrono.elapsed += dt;

        auto& state = w.ctx().get<BossSpawnState>();
        // Vagues
        if (chrono.elapsed >= 5.0f) {
            SpawnDiverseWave(w, rng, state.phase);
            chrono.elapsed = 0.0f;
            state.phase += 1;
        }

        // Météores isolés, indépendants des vagues
        if (meteorElapsed >= GetMeteorInterval(state.phase)) {
            SpawnMeteors(w, rng);
            meteorElapsed = 0.0f;
        }

        BossSpawnSystem(w, plys, state);
    }
}
