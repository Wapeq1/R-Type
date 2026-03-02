#include "FlappyServerGame.hpp"
#include "../../../Engine/engine_core/ECS/Components/Motion.hpp"
#include "../../../Engine/engine_core/ECS/Components/Player.hpp"
#include "../../../Engine/engine_core/ECS/Components/Camera.hpp"
#include "../../../Engine/engine_core/ECS/Components/PlayerStat.hpp"
#include "../../../Engine/engine_core/ECS/Components/NetRendererID.hpp"
#include "../../../Engine/engine_core/ECS/Components/BoxCollider.hpp"
#include "../../../Engine/engine_core/ECS/InputsHandler/InputManager.hpp"
#include "../../../Engine/engine_core/ECS/Systems/GravitySystem.hpp"
#include "../../../Engine/engine_core/ECS/Systems/CameraUpdateSystem.hpp"
#include "../../../Engine/engine_core/ECS/Systems/SnapshotSendSystem.hpp"
#include "../../../Engine/engine_core/ECS/Systems/InputStateReceiveSystem.hpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <vector>
#include <array>
#include <sstream>

namespace flappy{

    constexpr float WORLD_WIDTH = 800.f;
    constexpr float HALF_WORLD_HEIGHT = 500.f;
    constexpr float GROUND_HEIGHT = 160.f;
    constexpr float PIPE_WIDTH = 80.f;
    constexpr float PIPE_SPEED = 180.f;
    constexpr float GAP_HEIGHT = 170.f;
    constexpr float GRAVITY = 900.f;
    constexpr float FLAP_IMPULSE = -350.f;

    struct Bird {
        bool alive = true;
    };

    struct PlayerAlive {
    };

    struct Pipe {
        bool isTop = false;
        bool scored = false; // only used on bottom pipes
    };

    struct RectRenderable {
        float w = 32.f;
        float h = 16.f;
        sf::Color color = sf::Color::White;
        int z = 0;
        float rotation = 0.f;
    };

    struct GameState {
        bool started = false;
        bool gameOver = false;
        float gsSendTimer = 0.f;
        float gsSendDelay = 0.5f;

        bool resetRequested = false;
        bool useNight = false;
        float spawnTimer = 0.f;
        float spawnInterval = 2.f;
        unsigned int playersAlive = 1;
    };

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

            if (birds[i] && birds[i]->alive) {
                m.velocityY += GRAVITY * dt;
                m.velocityY = std::clamp(m.velocityY, -480.f, 520.f);
                t.rotation = std::clamp(m.velocityY * 0.12f, -25.f, 60.f);
            }

            t.x += m.velocityX * dt;
            t.y += m.velocityY * dt;
        }
    }


    void movement_system(ecs::World &w, const float dt, ecs::sparse_array<Transform>& tarr, ecs::sparse_array<Motion>& mots, ecs::sparse_array<PlayerStat>& plys)
    {
        GameState &gs = w.ctx().get<GameState>();

        for (size_t i = 0; i < tarr.size(); ++i) {
            if (!plys[i] || !mots[i] || !tarr[i])
                continue;

            Motion& m = *mots[i];
            Transform& t = *tarr[i];

            const bool flapPressed = w.npt().isHeld(plys[i]->ownedBy, ecs::KeyCode::Key_Space);

            if (!flapPressed)
                continue;

            if (gs.gameOver && flapPressed) {
                gs.resetRequested = true;
                continue;
            }

            m.velocityY = FLAP_IMPULSE;
            gs.started = true;
        }
    }

    void BirdInputSystem(ecs::World &w, const float dt, ecs::sparse_array<Bird> &birds,ecs::sparse_array<NetRendererID> &RendIDs, ecs::sparse_array<PlayerStat>& plys)
    {
        GameState &gs = w.ctx().get<GameState>();

        for (size_t i = 0; i < birds.size(); ++i) {
            if (!birds[i] || !RendIDs[i] || !plys[i])
                continue;

            const bool leftPressed = w.npt().wasPressed(plys[i]->ownedBy, ecs::KeyCode::Key_Left);
            const bool rightPressed = w.npt().wasPressed(plys[i]->ownedBy, ecs::KeyCode::Key_Right);

            if (!gs.started && leftPressed) {
                if (RendIDs[i]->id == 1) {
                    RendIDs[i]->id = 3;
                } else {
                    --RendIDs[i]->id;
                }
                std::cout << "changed sprite id to " << RendIDs[i]->id << std::endl;
            }

            if (!gs.started && rightPressed) {
                if (RendIDs[i]->id == 3) {
                    RendIDs[i]->id = 1;
                } else {
                    ++RendIDs[i]->id;
                }
                std::cout << "changed sprite id to " << RendIDs[i]->id << std::endl;
            }
        }
    }

    uint32_t generateGameSeed()
    {
        return static_cast<uint32_t>(
            std::chrono::high_resolution_clock::now()
                .time_since_epoch().count()
        );
    }

    bool overlap(const Transform &a, const BoxCollider &ra, const Transform &b, const BoxCollider &rb) {
        const float ax1 = (a.x + ra.positionX) - ra.width * 0.5f;
        const float ax2 = (a.x + ra.positionX) + ra.width * 0.5f;
        const float ay1 = (a.y + ra.positionY) - ra.height * 0.5f;
        const float ay2 = (a.y + ra.positionY) + ra.height * 0.5f;

        const float bx1 = (b.x + rb.positionX) - rb.width * 0.5f;
        const float bx2 = (b.x + rb.positionX) + rb.width * 0.5f;
        const float by1 = (b.y + rb.positionY) - rb.height * 0.5f;
        const float by2 = (b.y + rb.positionY) + rb.height * 0.5f;

        const bool xOverlap = ax1 < bx2 && ax2 > bx1;
        const bool yOverlap = ay1 < by2 && ay2 > by1;
        return xOverlap && yOverlap;
    }

    void CollisionSystem(ecs::World &w, const float /*dt*/,
        ecs::sparse_array<Bird> &birds,
        ecs::sparse_array<Pipe> &pipes,
        ecs::sparse_array<Transform> &transforms,
        ecs::sparse_array<BoxCollider> &collids,
        ecs::sparse_array<Motion> &motions)
    {
        GameState &gs = w.ctx().get<GameState>();
        if (gs.gameOver)
            return;

        std::vector<size_t> pipeIds;
        pipeIds.reserve(pipes.size());
        for (size_t i = 0; i < pipes.size(); ++i)
            if (pipes[i] && transforms[i] && collids[i])
                pipeIds.push_back(i);

        for (size_t i = 0; i < birds.size(); ++i) {
            if (!birds[i] || !birds[i]->alive || !collids[i] || !transforms[i])
                continue;

            const Transform &bt = *transforms[i];
            const BoxCollider &bc = *collids[i];

            // Hit top or ground
            if ((bt.y + bc.positionY) - bc.height <= -(HALF_WORLD_HEIGHT) || (bt.y + bc.positionY) + bc.height >= (HALF_WORLD_HEIGHT) - GROUND_HEIGHT) {
                birds[i]->alive = false;
                --gs.playersAlive;
                if (gs.playersAlive <= 0) {
                    gs.gameOver = true;
                }
            }

            for (size_t pi : pipeIds) {
                if (overlap(bt, bc, *transforms[pi],  *collids[pi])) {
                    birds[i]->alive = false;
                    --gs.playersAlive;
                    if (gs.playersAlive <= 0) {
                        gs.gameOver = true;
                    }
                    break;
                }
            }
        }
    }

    void ResetSystem(ecs::World &w, const float dt,
        ecs::sparse_array<Bird> &birds,
        ecs::sparse_array<Transform> &transforms,
        ecs::sparse_array<Motion> &motions)
    {
        (void)dt;
        GameState &gs = w.ctx().get<GameState>();
        if (!gs.resetRequested)
            return;

        gs.resetRequested = false;
        gs.started = false;
        gs.gameOver = false;

        for (size_t i = 0; i < birds.size(); ++i) {
            if (!birds[i] || !transforms[i] || !motions[i])
                continue;

            Motion& m = *motions[i];
            Transform& t = *transforms[i];

            t.x = 0.f;
            t.y = 0.f;
            t.rotation = 0.f;
            t.scale = 1.f;

            m.velocityX = 0.f;
            m.velocityY = 0.f;
            m.forceX = 0.f;
            m.forceY = 0.f;
        }
    }

    void PipeSpawnSystem(ecs::World &w, const float dt,
        ecs::sparse_array<Pipe> &pipes)
    {
        (void)pipes;
        GameState &gs = w.ctx().get<GameState>();
        std::mt19937& rng = w.ctx().get<std::mt19937>();
        if (!gs.started || gs.gameOver)
            return;

        gs.spawnTimer += dt;
        if (gs.spawnTimer < gs.spawnInterval)
            return;
        gs.spawnTimer = 0.f;

        const float minY = 80.f + GAP_HEIGHT * 0.5f;
        const float maxY = HALF_WORLD_HEIGHT * 2 - GROUND_HEIGHT - GAP_HEIGHT * 0.5f - 40.f;
        std::uniform_real_distribution<float> gapCenterDist(minY, maxY);
        const float gapCenter = gapCenterDist(rng);
        const float topHeight = std::max(20.f, gapCenter - GAP_HEIGHT * 0.5f);
        const float bottomHeight = std::max(20.f, HALF_WORLD_HEIGHT * 2 - GROUND_HEIGHT - gapCenter - GAP_HEIGHT * 0.5f);
        const float spawnX = WORLD_WIDTH + PIPE_WIDTH;

        auto spawnPipe = [&](float height, bool isTop) {
            ecs::entity e = w.registry.spawn_entity();
            float y = isTop ? (height * 0.5f) : (HALF_WORLD_HEIGHT * 2 - GROUND_HEIGHT - height * 0.5f);
            auto &trans = w.registry.add_component<Transform>(e, Transform{spawnX, y, 180.f * isTop, 3.f});

            Motion m{};
            m.velocityX = -PIPE_SPEED;
            w.registry.add_component<Motion>(e, m);

            w.registry.add_component<NetRendererID>(
                e,
                ECS_COMPAT_INIT(
                    NetRendererID,
                    static_cast<uint16_t>(flappy::VisualAssetID::PipeGreen)));
            w.registry.add_component<NetworkReplicated>(
                e,
                ECS_COMPAT_INIT(NetworkReplicated, w.newNetID(), 0));
            auto& rect = flappy::AssetIDtoPath.at(flappy::VisualAssetID::PipeGreen).rect;
            w.registry.add_component<BoxCollider>(
                e,
                ECS_COMPAT_INIT(
                    BoxCollider,
                    0.f, 0.f,
                    static_cast<float>(rect.size.x) * trans->scale,
                    static_cast<float>(rect.size.y) * trans->scale));
            // std::cout << "pipe collider x " << rect.size.x << " collider y " << rect.size.y << std::endl;
            if (isTop)
                trans->y -= static_cast<float>(rect.size.y) * 1.1;
            else
                trans->y += static_cast<float>(rect.size.y) * 1.1;
            trans->y -= 500.f;
            // trans->y = -820.f;
            w.registry.add_component<Pipe>(e, Pipe{isTop, false});
        };

        spawnPipe(topHeight, true);
        spawnPipe(bottomHeight, false);
    }

    void PipeCleanupSystem(ecs::World &w, const float /*dt*/,
        ecs::sparse_array<Pipe> &pipes,
        ecs::sparse_array<Transform> &transforms)
    {
        std::vector<ecs::entity> toKill;
        for (size_t i = 0; i < pipes.size(); ++i) {
            if (!pipes[i] || !transforms[i])
                continue;
            if (transforms[i]->x < -PIPE_WIDTH - 500.f)
                toKill.push_back(w.registry.entity_from_index(i));
        }
        for (auto e : toKill)
            w.registry.kill_entity(e);
    }

    void GameStateSendSystem(ecs::World& w, const float dt) {
        auto& netCtx = w.ctx().get<ServerNetworkContext>();
        GameState &gs = w.ctx().get<GameState>();

        gs.gsSendTimer += dt;

        if (gs.gsSendTimer < gs.gsSendDelay)
            return;

        Message msg;
        msg.payload.reserve(9);
        msg.payload.push_back(MSG_STARTED);

        net::write(msg.payload, gs.started);

        msg.length = static_cast<uint128_t>(msg.payload.size());
        msg.crc = 0;

        std::cout << "game started state now is " << gs.started << std::endl; 

        for (auto& p : netCtx.players) {
            netCtx.server->sendUDP(msg, p.udpEndpoint);
        }
        gs.gsSendTimer = 0.f;
    }

} // namespace flappy

FlappyServerGame::~FlappyServerGame() {
    stop();
}

void FlappyServerGame::start(
    NetworkServer* server,
    const std::vector<PlayerPseudoAndEndpoint>& players,
    bool isServer)
{
    if (_running.load()) {
        std::cerr << "[FlappyServerGame] Game is already running!" << std::endl;
        return;
    }
    
    std::cout << "[FlappyServerGame] Starting game with " << players.size() << " players" << std::endl;

    _running = true;
    // runGameLoop
    runGameLoop(server, players, isServer);
}

void FlappyServerGame::stop()
{
    if (!_running.load()) {
        return;
    }
    
    std::cout << "[FlappyServerGame] Stopping game..." << std::endl;
    _running = false;
    
    std::cout << "[FlappyServerGame] Game stopped" << std::endl;
}

void FlappyServerGame::handleUDPMessage(const Message& msg, const asio::ip::udp::endpoint& sender)
{
    if (_inbox == nullptr) {
        // no inbox to store message
        return;
    }

    if (msg.payload.empty()) {
        // basic security check
        return;
    }

    // Find player ID from endpoint
    auto pid = _inbox->getPlayerIDFromEndpoint(sender);
    if (!pid) {
        // message received from unkown player?
        return;
    }

    ecs::PlayerID playerId = *pid;

    // Parse message type
    uint8_t type = msg.payload[0];

    ecs::NetworkMessage netMsg;
    netMsg.type = type;
    netMsg.playerId = playerId;

    // Copy remaining payload as data
    if (msg.payload.size() > 1) {
        netMsg.data.assign(
            msg.payload.begin() + 1,
            msg.payload.end()
        );
    }

    // Push into ECS inbox receiver queue
    _inbox->queues[netMsg.type].push(netMsg);
}


bool FlappyServerGame::isRunning() const {
    return _running.load();
}

void FlappyServerGame::runGameLoop(NetworkServer* server, std::vector<PlayerPseudoAndEndpoint> players, bool isServer) {
    std::cout << "[FlappyServerGame] Game loop starting (isServer=" << isServer << ")..." << std::endl;
    
    // Create ECS world
    ecs::Engine engine;
    ecs::World& world = engine.create_world(!isServer); // graphics only on client

    // stores inbox so the handleUDPMessage method can store user messages
    _inbox = &world.networkInbox();

    // setup map of player id through hash for faster lookup
    _inbox->setEndpointToPlayerFromPlayerInfo(players);

    // Setup network context
    ServerNetworkContext& netCtx = world.ctx().emplace<ServerNetworkContext>();
    netCtx.server = server;
    netCtx.isServer = isServer;
    
    //store all players
    netCtx.players = std::move(players);
    
    // Initialize the game
    initializeGame(world, isServer);
    engine.run(world);

    // setd inbox to null to make sure rcv method doesnt stores messages to a dead pointer
    _inbox = nullptr;

    std::cout << "[FlappyServerGame] Game loop ended" << std::endl;
}

void FlappyServerGame::registerComponents(ecs::World& world)
{
    world.registry.register_component<NetworkReplicated>();
    world.registry.register_component<Transform>();
    world.registry.register_component<Motion>();
    world.registry.register_component<Renderable>();
    world.registry.register_component<PlayerStat>();
    world.registry.register_component<NetRendererID>();
    world.registry.register_component<flappy::Bird>();
    world.registry.register_component<flappy::Pipe>();
}


void FlappyServerGame::generatePlayers(ecs::World& world) {
    ServerNetworkContext& netCtx = world.ctx().get<ServerNetworkContext>();
    float posx = 0.f;
    float posy = 0.f;

    unsigned int i = 0;

    for (; i < netCtx.players.size(); ++i) {
        auto pid = _inbox->getPlayerIDFromEndpoint(netCtx.players[i].udpEndpoint);
        if (!pid) {
            std::cout << "[FlappyServerGame] tryin got crearte from unknown endpoint\n";
            // message received from unkown player
            return;
        }
        ecs::entity e = world.registry.spawn_entity();
        auto& trans = world.registry.add_component<Transform>(
            e,
            ECS_COMPAT_INIT(Transform, 0.f, 0.f, 0.f, 1.8f));
        world.registry.add_component<Motion>(
            e,
            ECS_COMPAT_INIT(Motion, 0.0f, 0.0f, 0.0f, 0.0f, 280.0f, 1.0f));
        world.registry.add_component<PlayerStat>(
            e,
            ECS_COMPAT_INIT(PlayerStat, netCtx.players[i].pseudo, *pid));
        world.registry.add_component<Renderable>(e, ECS_COMPAT_INIT(Renderable, true));
        world.registry.add_component<NetRendererID>(
            e,
            ECS_COMPAT_INIT(
                NetRendererID,
                static_cast<uint16_t>(flappy::VisualAssetID::Player1)));
        world.registry.add_component<NetworkReplicated>(
            e,
            ECS_COMPAT_INIT(NetworkReplicated, world.newNetID(), *pid));
        auto& rect = flappy::AssetIDtoPath.at(flappy::VisualAssetID::Player1).rect;
        world.registry.add_component<BoxCollider>(
            e,
            ECS_COMPAT_INIT(
                BoxCollider,
                0.f, 0.f,
                static_cast<float>(rect.size.x * trans->scale),
                static_cast<float>(rect.size.y * trans->scale)));
        world.registry.add_component<flappy::Bird>(
            e,
            ECS_COMPAT_INIT_EMPTY(flappy::Bird));


        std::cout << "[FlappyServerGame] Created player named " << netCtx.players[i].pseudo << " with id " << *pid << std::endl;
    }

    std::cout << "resources added plyer count is " << i << std::endl;
    flappy::GameState &gs = world.ctx().get<flappy::GameState>();
    gs.playersAlive = i;
}

void FlappyServerGame::addSystems(ecs::World& world) {
    world.add_system<>(ecs::InputStateReceiveSystem);
    world.add_system<flappy::Bird, NetRendererID, PlayerStat>(flappy::BirdInputSystem);
    world.add_system<Transform, Motion, PlayerStat>(flappy::movement_system);
    world.add_system<Motion, Transform, flappy::Bird>(flappy::PhysicsSystem);
    world.add_system<flappy::Bird, flappy::Pipe, Transform, BoxCollider, Motion>(flappy::CollisionSystem);
    world.add_system<flappy::Pipe>(flappy::PipeSpawnSystem);
    world.add_system<flappy::Pipe, Transform>(flappy::PipeCleanupSystem);
    world.add_system<>(flappy::GameStateSendSystem);
    world.add_system<>(ecs::SnapshotSendSystem);
}

void FlappyServerGame::setupBasics(ecs::World& world) {
}

void FlappyServerGame::initializeGame(ecs::World& world, bool isServer) {
    std::cout << "[FlappyServerGame] Initializing game (isServer=" << isServer << ")..." << std::endl;
    
    // generate seed for game rng
    uint32_t seed = flappy::generateGameSeed();
    world.ctx().emplace<std::mt19937>(seed);
    world.ctx().emplace<flappy::GameState>();
    
    registerComponents(world);
    generatePlayers(world);
    setupBasics(world);

    addSystems(world);
    std::cout << "[FlappyServerGame] Game initialized" << std::endl;
}
