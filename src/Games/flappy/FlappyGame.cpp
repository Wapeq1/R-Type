#include "FlappyGame.hpp"

#include "Ecs.hpp"
#include "Components/Motion.hpp"
#include "Components/Transform.hpp"
#include "InputsHandler/InputManager.hpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {

constexpr float WORLD_WIDTH = 800.f;
constexpr float WORLD_HEIGHT = 600.f;
constexpr float GROUND_HEIGHT = 80.f;
constexpr float PIPE_WIDTH = 80.f;
constexpr float PIPE_SPEED = 180.f;
constexpr float GAP_HEIGHT = 170.f;
constexpr float GRAVITY = 900.f;
constexpr float FLAP_IMPULSE = -350.f;

struct RectRenderable {
    float w = 32.f;
    float h = 16.f;
    sf::Color color = sf::Color::White;
    int z = 0;
    float rotation = 0.f;
};

struct Bird {};

struct Pipe {
    bool isTop = false;
    bool scored = false; // only used on bottom pipes
};

struct Ground {};

struct GameState {
    bool started = false;
    bool gameOver = false;
    bool resetRequested = false;
    bool flapAfterReset = false;
    bool useNight = false;
    int score = 0;
    int best = 0;
    float spawnTimer = 0.f;
    float spawnInterval = 1.35f;
    float animTimer = 0.f;
    int animFrame = 0;
};

struct GameRefs {
    explicit GameRefs(ecs::entity b) : bird(b) {}
    ecs::entity bird;
};

struct FlappyTextures {
    bool loaded = false;
    std::filesystem::path root;
    sf::Texture backgroundDay;
    sf::Texture backgroundNight;
    sf::Texture pipe;
    sf::Texture base;
    std::array<sf::Texture, 3> bird;
    sf::Texture gameOver;
    sf::Texture message;
    std::array<sf::Texture, 10> digits;
};

std::filesystem::path findAssetRoot(void) {
    const std::array<std::filesystem::path, 4> candidates = {
        std::filesystem::path("assets"),
        std::filesystem::path("src/Games/flappy/assets"),
        std::filesystem::path("../../src/Games/flappy/assets"),
        std::filesystem::path("../../../../src/Games/flappy/assets")
    };
    for (const auto &p : candidates) {
        if (std::filesystem::exists(p))
            return std::filesystem::absolute(p);
    }
    return {};
}

bool loadFlappyTextures(FlappyTextures &tx, const std::filesystem::path &root) {
    auto loadTex = [&](sf::Texture &t, const std::string &file) {
        return t.loadFromFile((root / "sprites" / file).string());
    };

    bool ok = true;
    ok &= loadTex(tx.backgroundDay, "background-day.png");
    ok &= loadTex(tx.backgroundNight, "background-night.png");
    ok &= loadTex(tx.pipe, "pipe-green.png");
    ok &= loadTex(tx.base, "base.png");
    ok &= loadTex(tx.bird[0], "yellowbird-upflap.png");
    ok &= loadTex(tx.bird[1], "yellowbird-midflap.png");
    ok &= loadTex(tx.bird[2], "yellowbird-downflap.png");
    ok &= loadTex(tx.gameOver, "gameover.png");
    ok &= loadTex(tx.message, "message.png");
    for (int i = 0; i < 10; ++i) {
        ok &= loadTex(tx.digits[static_cast<size_t>(i)], std::to_string(i) + ".png");
    }

    tx.loaded = ok;
    tx.root = root;
    if (!ok) {
        std::cerr << "[Flappy] Failed to load some textures from " << root << ", falling back to rectangles.\n";
    }
    return ok;
}

bool overlap(const Transform &a, const RectRenderable &ra, const Transform &b, const RectRenderable &rb) {
    const float ax1 = a.x - ra.w * 0.5f;
    const float ax2 = a.x + ra.w * 0.5f;
    const float ay1 = a.y - ra.h * 0.5f;
    const float ay2 = a.y + ra.h * 0.5f;

    const float bx1 = b.x - rb.w * 0.5f;
    const float bx2 = b.x + rb.w * 0.5f;
    const float by1 = b.y - rb.h * 0.5f;
    const float by2 = b.y + rb.h * 0.5f;

    const bool xOverlap = ax1 < bx2 && ax2 > bx1;
    const bool yOverlap = ay1 < by2 && ay2 > by1;
    return xOverlap && yOverlap;
}

void BirdInputSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Bird> &birds,
    ecs::sparse_array<Motion> &motions)
{
    (void)dt;
    GameState &gs = w.ctx().get<GameState>();
    ecs::InputManager &input = w.npt();

    for (size_t i = 0; i < birds.size(); ++i) {
        if (!birds[i] || !motions[i])
            continue;

        Motion &m = *motions[i];
        const bool flapPressed = input.wasPressed(0, ecs::KeyCode::Key_Space) || input.wasPressed(0, ecs::KeyCode::Key_Up);

        if (gs.gameOver && flapPressed) {
            gs.resetRequested = true;
            gs.flapAfterReset = true;
            continue;
        }

        if (!flapPressed)
            continue;

        gs.started = true;
        m.velocityY = FLAP_IMPULSE;
    }
}

void PhysicsSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Motion> &motions,
    ecs::sparse_array<Transform> &transforms,
    ecs::sparse_array<Bird> &birds)
{
    GameState &gs = w.ctx().get<GameState>();
    if (!gs.started || gs.gameOver)
        return;

    for (size_t i = 0; i < motions.size(); ++i) {
        if (!motions[i] || !transforms[i])
            continue;

        Motion &m = *motions[i];
        Transform &t = *transforms[i];

        if (birds[i]) {
            m.velocityY += GRAVITY * dt;
            m.velocityY = std::clamp(m.velocityY, -480.f, 520.f);
        }

        t.x += m.velocityX * dt;
        t.y += m.velocityY * dt;
    }
}

void PipeSpawnSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Pipe> &pipes)
{
    (void)pipes;
    GameState &gs = w.ctx().get<GameState>();
    if (!gs.started || gs.gameOver)
        return;

    gs.spawnTimer += dt;
    if (gs.spawnTimer < gs.spawnInterval)
        return;
    gs.spawnTimer = 0.f;

    static std::mt19937 rng{std::random_device{}()};
    const float minY = 80.f + GAP_HEIGHT * 0.5f;
    const float maxY = WORLD_HEIGHT - GROUND_HEIGHT - GAP_HEIGHT * 0.5f - 40.f;
    std::uniform_real_distribution<float> gapCenterDist(minY, maxY);
    const float gapCenter = gapCenterDist(rng);
    const float topHeight = std::max(20.f, gapCenter - GAP_HEIGHT * 0.5f);
    const float bottomHeight = std::max(20.f, WORLD_HEIGHT - GROUND_HEIGHT - gapCenter - GAP_HEIGHT * 0.5f);
    const float spawnX = WORLD_WIDTH + PIPE_WIDTH;

    auto spawnPipe = [&](float height, bool isTop) {
        ecs::entity e = w.registry.spawn_entity();
        float y = isTop ? (height * 0.5f) : (WORLD_HEIGHT - GROUND_HEIGHT - height * 0.5f);
        w.registry.emplace_component<Transform>(e, Transform{spawnX, y, 0.f, 1.f});

        Motion m{};
        m.velocityX = -PIPE_SPEED;
        w.registry.emplace_component<Motion>(e, m);

        RectRenderable rr{};
        rr.w = PIPE_WIDTH;
        rr.h = height;
        rr.color = sf::Color(90, 200, 90);
        rr.z = 1;
        w.registry.emplace_component<RectRenderable>(e, rr);

        w.registry.emplace_component<Pipe>(e, Pipe{isTop, false});
    };

    spawnPipe(topHeight, true);
    spawnPipe(bottomHeight, false);
}

void PipeCleanupSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Pipe> &pipes,
    ecs::sparse_array<Transform> &transforms)
{
    (void)dt;
    std::vector<ecs::entity> toKill;
    for (size_t i = 0; i < pipes.size(); ++i) {
        if (!pipes[i] || !transforms[i])
            continue;
        if (transforms[i]->x < -PIPE_WIDTH - 10.f)
            toKill.push_back(w.registry.entity_from_index(i));
    }
    for (auto e : toKill)
        w.registry.kill_entity(e);
}

void ScoreSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Pipe> &pipes,
    ecs::sparse_array<Transform> &transforms,
    ecs::sparse_array<RectRenderable> &rects)
{
    (void)dt;
    GameState &gs = w.ctx().get<GameState>();
    if (!gs.started || gs.gameOver)
        return;

    const GameRefs &refs = w.ctx().get<GameRefs>();
    size_t birdIdx = refs.bird.id();
    if (birdIdx >= transforms.size() || !transforms[birdIdx] || !rects[birdIdx])
        return;
    const Transform &birdTr = *transforms[birdIdx];

    for (size_t i = 0; i < pipes.size(); ++i) {
        if (!pipes[i] || pipes[i]->isTop || pipes[i]->scored)
            continue;
        if (!transforms[i] || !rects[i])
            continue;

        const Transform &pt = *transforms[i];
        const RectRenderable &rr = *rects[i];
        if (pt.x + rr.w * 0.5f < birdTr.x) {
            pipes[i]->scored = true;
            gs.score += 1;
            gs.best = std::max(gs.best, gs.score);
        }
    }
}

void CollisionSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Bird> &birds,
    ecs::sparse_array<Pipe> &pipes,
    ecs::sparse_array<Transform> &transforms,
    ecs::sparse_array<RectRenderable> &rects,
    ecs::sparse_array<Motion> &motions)
{
    (void)dt;
    GameState &gs = w.ctx().get<GameState>();
    if (gs.gameOver)
        return;

    std::vector<size_t> birdIds;
    for (size_t i = 0; i < birds.size(); ++i)
        if (birds[i] && transforms[i] && rects[i] && motions[i])
            birdIds.push_back(i);

    std::vector<size_t> pipeIds;
    pipeIds.reserve(pipes.size());
    for (size_t i = 0; i < pipes.size(); ++i)
        if (pipes[i] && transforms[i] && rects[i])
            pipeIds.push_back(i);

    for (size_t bi : birdIds) {
        const Transform &bt = *transforms[bi];
        const RectRenderable &br = *rects[bi];

        // Hit top or ground
        if (bt.y - br.h * 0.5f <= 0.f || bt.y + br.h * 0.5f >= WORLD_HEIGHT - GROUND_HEIGHT) {
            gs.gameOver = true;
        }

        for (size_t pi : pipeIds) {
            if (overlap(bt, br, *transforms[pi], *rects[pi])) {
                gs.gameOver = true;
                break;
            }
        }

        if (gs.gameOver) {
            motions[bi]->velocityX = 0.f;
            motions[bi]->velocityY = 0.f;
            break;
        }
    }
}

void ResetSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Bird> &birds,
    ecs::sparse_array<Pipe> &pipes,
    ecs::sparse_array<Transform> &transforms,
    ecs::sparse_array<Motion> &motions)
{
    (void)dt;
    GameState &gs = w.ctx().get<GameState>();
    if (!gs.resetRequested)
        return;

    gs.resetRequested = false;
    const bool shouldFlap = gs.flapAfterReset;
    gs.flapAfterReset = false;
    gs.started = false;
    gs.gameOver = false;
    gs.score = 0;
    gs.spawnTimer = 0.f;

    const GameRefs &refs = w.ctx().get<GameRefs>();
    size_t birdIdx = refs.bird.id();
    if (birdIdx < transforms.size() && transforms[birdIdx])
        *transforms[birdIdx] = Transform{WORLD_WIDTH * 0.25f, WORLD_HEIGHT * 0.5f, 0.f, 1.f};
    if (birdIdx < motions.size() && motions[birdIdx]) {
        motions[birdIdx]->velocityX = 0.f;
        motions[birdIdx]->velocityY = 0.f;
        motions[birdIdx]->forceX = 0.f;
        motions[birdIdx]->forceY = 0.f;
        if (shouldFlap) {
            motions[birdIdx]->velocityY = FLAP_IMPULSE;
            gs.started = true;
        }
    }

    std::vector<ecs::entity> toKill;
    for (size_t i = 0; i < pipes.size(); ++i)
        if (pipes[i])
            toKill.push_back(w.registry.entity_from_index(i));
    for (auto e : toKill)
        w.registry.kill_entity(e);
}

void RectRenderSystem(ecs::World &w, const float dt,
    ecs::sparse_array<Transform> &transforms,
    ecs::sparse_array<RectRenderable> &rects,
    ecs::sparse_array<Bird> &birds,
    ecs::sparse_array<Motion> &motions,
    ecs::sparse_array<Ground> &grounds,
    ecs::sparse_array<Pipe> &pipes)
{
    GameState &gs = w.ctx().get<GameState>();
    FlappyTextures &tx = w.ctx().get<FlappyTextures>();

    auto &window = w.gfx().window();

    if (tx.loaded) {
        const sf::Texture &bg = gs.useNight ? tx.backgroundNight : tx.backgroundDay;
        const float bgScale = (WORLD_HEIGHT - GROUND_HEIGHT) / static_cast<float>(bg.getSize().y);
        const float bgWidth = static_cast<float>(bg.getSize().x) * bgScale;
        for (float x = 0.f; x < WORLD_WIDTH + bgWidth; x += bgWidth) {
            sf::Sprite s(bg);
            s.setScale(sf::Vector2f{bgScale, bgScale});
            s.setOrigin(sf::Vector2f{bg.getSize().x * 0.5f, bg.getSize().y * 0.5f});
            s.setPosition(sf::Vector2f{x + bgWidth * 0.5f, (WORLD_HEIGHT - GROUND_HEIGHT) * 0.5f});
            window.draw(s);
        }
    }

    std::vector<size_t> drawIds;
    drawIds.reserve(rects.size());
    for (size_t i = 0; i < rects.size(); ++i) {
        if (rects[i] && transforms[i])
            drawIds.push_back(i);
    }

    std::sort(drawIds.begin(), drawIds.end(), [&](size_t a, size_t b) {
        return rects[a]->z < rects[b]->z;
    });

    for (size_t idx : drawIds) {
        RectRenderable rr = *rects[idx];
        const Transform &tr = *transforms[idx];

        if (tx.loaded) {
            if (grounds[idx]) {
                const sf::Texture &base = tx.base;
                const float scale = GROUND_HEIGHT / static_cast<float>(base.getSize().y);
                const float tileW = static_cast<float>(base.getSize().x) * scale;
                for (float x = -tileW * 0.5f; x < WORLD_WIDTH + tileW; x += tileW) {
                    sf::Sprite s(base);
                    s.setScale(sf::Vector2f{scale, scale});
                    s.setOrigin(sf::Vector2f{base.getSize().x * 0.5f, base.getSize().y * 0.5f});
                    s.setPosition(sf::Vector2f{x + tileW * 0.5f, tr.y});
                    window.draw(s);
                }
                continue;
            }
            if (pipes[idx]) {
                const sf::Texture &pipeTex = tx.pipe;
                const float scaleX = rr.w / static_cast<float>(pipeTex.getSize().x);
                const float scaleY = rr.h / static_cast<float>(pipeTex.getSize().y);
                sf::Sprite s(pipeTex);
                s.setOrigin(sf::Vector2f{pipeTex.getSize().x * 0.5f, pipeTex.getSize().y * 0.5f});
                s.setScale(sf::Vector2f{scaleX, pipes[idx]->isTop ? -scaleY : scaleY});
                s.setPosition(sf::Vector2f{tr.x, tr.y});
                window.draw(s);
                continue;
            }
            if (birds[idx]) {
                rr.color = gs.gameOver ? sf::Color(220, 80, 80) : rr.color;

                gs.animTimer += dt;
                if (gs.animTimer >= 0.12f) {
                    gs.animTimer = 0.f;
                    gs.animFrame = (gs.animFrame + 1) % 3;
                }
                const sf::Texture &birdTex = tx.bird[static_cast<size_t>(gs.animFrame)];
                const float scale = rr.h / static_cast<float>(birdTex.getSize().y);

                sf::Sprite s(birdTex);
                s.setOrigin(sf::Vector2f{birdTex.getSize().x * 0.5f, birdTex.getSize().y * 0.5f});
                s.setScale(sf::Vector2f{scale, scale});

                float rot = rr.rotation + tr.rotation;
                if (motions[idx])
                    rot += std::clamp(motions[idx]->velocityY * 0.12f, -25.f, 60.f);
                s.setRotation(sf::degrees(rot));
                s.setPosition(sf::Vector2f{tr.x, tr.y});
                window.draw(s);
                continue;
            }
        }

        if (birds[idx]) {
            rr.color = gs.gameOver ? sf::Color(220, 80, 80) : rr.color;
        }

        sf::RectangleShape shape({rr.w, rr.h});
        shape.setFillColor(rr.color);
        shape.setOrigin(sf::Vector2f{rr.w * 0.5f, rr.h * 0.5f});
        shape.setPosition(sf::Vector2f{tr.x, tr.y});
        shape.setRotation(sf::degrees(rr.rotation + tr.rotation));
        shape.setScale(sf::Vector2f{tr.scale, tr.scale});
        window.draw(shape);
    }

    if (tx.loaded) {
        if (!gs.started && !gs.gameOver) {
            sf::Sprite s(tx.message);
            const float scale = 1.2f;
            s.setScale(sf::Vector2f{scale, scale});
            s.setOrigin(sf::Vector2f{tx.message.getSize().x * 0.5f, tx.message.getSize().y * 0.5f});
            s.setPosition(sf::Vector2f{WORLD_WIDTH * 0.5f, WORLD_HEIGHT * 0.42f});
            window.draw(s);
        }
        if (gs.gameOver) {
            sf::Sprite s(tx.gameOver);
            s.setOrigin(sf::Vector2f{tx.gameOver.getSize().x * 0.5f, tx.gameOver.getSize().y * 0.5f});
            s.setPosition(sf::Vector2f{WORLD_WIDTH * 0.5f, WORLD_HEIGHT * 0.30f});
            window.draw(s);
        }
    }

    if (tx.loaded) {
        const float digitScale = 1.4f;
        std::string scoreStr = std::to_string(std::max(0, gs.score));
        float totalWidth = 0.f;
        for (char c : scoreStr) {
            const sf::Texture &t = tx.digits[static_cast<size_t>(c - '0')];
            totalWidth += static_cast<float>(t.getSize().x) * digitScale;
        }
        float x = WORLD_WIDTH * 0.5f - totalWidth * 0.5f;
        const float y = 34.f;
        for (char c : scoreStr) {
            const sf::Texture &t = tx.digits[static_cast<size_t>(c - '0')];
            sf::Sprite s(t);
            s.setScale(sf::Vector2f{digitScale, digitScale});
            s.setPosition(sf::Vector2f{x, y});
            window.draw(s);
            x += static_cast<float>(t.getSize().x) * digitScale;
        }
    }
}

} // namespace

class FlappyGame {
public:
    FlappyGame() : _world(_engine.create_world(true)) {}

    void setup() {
        _world.register_component<Motion>();
        _world.register_component<RectRenderable>();
        _world.register_component<Bird>();
        _world.register_component<Pipe>();
        _world.register_component<Transform>();
        _world.register_component<Ground>();

        GameState &gs = _world.ctx().emplace<GameState>();
        gs.spawnInterval = 1.35f;
        {
            std::mt19937 rng{std::random_device{}()};
            std::uniform_int_distribution<int> pick(0, 1);
            gs.useNight = (pick(rng) == 1);
        }

        FlappyTextures &tx = _world.ctx().emplace<FlappyTextures>();
        const std::filesystem::path assetRoot = findAssetRoot();
        if (!assetRoot.empty()) {
            loadFlappyTextures(tx, assetRoot);
        } else {
            std::cerr << "[Flappy] Assets folder not found, using rectangles only.\n";
        }

        ecs::entity bird = _world.registry.spawn_entity();
        _world.registry.emplace_component<Transform>(bird, Transform{WORLD_WIDTH * 0.25f, WORLD_HEIGHT * 0.5f, 0.f, 1.f});
        Motion birdMotion{};
        birdMotion.maxSpeed = 0.f;
        _world.registry.emplace_component<Motion>(bird, birdMotion);

        RectRenderable birdRect{};
        birdRect.w = 34.f;
        birdRect.h = 26.f;
        birdRect.color = sf::Color(250, 200, 70);
        birdRect.z = 2;
        _world.registry.emplace_component<RectRenderable>(bird, birdRect);

        _world.registry.emplace_component<Bird>(bird, Bird{});
        GameRefs &refs = _world.ctx().emplace<GameRefs>(bird);
        (void)refs;

        ecs::entity ground = _world.registry.spawn_entity();
        _world.registry.emplace_component<Transform>(ground, Transform{WORLD_WIDTH * 0.5f, WORLD_HEIGHT - GROUND_HEIGHT * 0.5f, 0.f, 1.f});
        RectRenderable groundRect{};
        groundRect.w = WORLD_WIDTH;
        groundRect.h = GROUND_HEIGHT;
        groundRect.color = sf::Color(60, 60, 60);
        groundRect.z = 0;
        _world.registry.emplace_component<RectRenderable>(ground, groundRect);
        _world.registry.emplace_component<Ground>(ground, Ground{});

        _world.add_system<Bird, Motion>(BirdInputSystem);
        _world.add_system<Bird, Pipe, Transform, Motion>(ResetSystem);
        _world.add_system<Motion, Transform, Bird>(PhysicsSystem);
        _world.add_system<Pipe>(PipeSpawnSystem);
        _world.add_system<Pipe, Transform>(PipeCleanupSystem);
        _world.add_system<Bird, Pipe, Transform, RectRenderable, Motion>(CollisionSystem);
        _world.add_system<Pipe, Transform, RectRenderable>(ScoreSystem);
        _world.add_system<Transform, RectRenderable, Bird, Motion, Ground, Pipe>(RectRenderSystem);
    }

    void run() {
        std::cout << "[Flappy] SPACE to flap, survive the randomly spaced pipes.\n";
        _engine.run(_world);
    }

private:
    ecs::Engine _engine;
    ecs::World &_world;
};

void start_flappy(void) {
    FlappyGame game;
    game.setup();
    game.run();
}
