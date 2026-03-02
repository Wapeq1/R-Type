#include "RtypeServerGame.hpp"
#include "../../../Engine/engine_core/ECS/Components/Motion.hpp"
#include "../../../Engine/engine_core/ECS/Components/Player.hpp"
#include "../../../Engine/engine_core/ECS/Components/Camera.hpp"
#include "../../../Engine/engine_core/ECS/Components/PlayerStat.hpp"
#include "../../../Engine/engine_core/ECS/Components/NetRendererID.hpp"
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

RTypeServerGame::~RTypeServerGame() {
    stop();
}

void RTypeServerGame::start(
    NetworkServer* server,
    const std::vector<PlayerPseudoAndEndpoint>& players,
    bool isServer)
{
    if (_running.load()) {
        std::cerr << "[RTypeServerGame] Game is already running!" << std::endl;
        return;
    }
    
    std::cout << "[RTypeServerGame] Starting game with " << players.size() << " players" << std::endl;

    _running = true;
    // runGameLoop
    runGameLoop(server, players, isServer);
}

void RTypeServerGame::stop()
{
    if (!_running.load()) {
        return;
    }
    
    std::cout << "[RTypeServerGame] Stopping game..." << std::endl;
    _running = false;
    
    std::cout << "[RTypeServerGame] Game stopped" << std::endl;
}

void RTypeServerGame::handleUDPMessage(const Message& msg, const asio::ip::udp::endpoint& sender)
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


bool RTypeServerGame::isRunning() const {
    return _running.load();
}

void RTypeServerGame::runGameLoop(NetworkServer* server, std::vector<PlayerPseudoAndEndpoint> players, bool isServer) {
    std::cout << "[RTypeServerGame] Game loop starting (isServer=" << isServer << ")..." << std::endl;
    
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

    std::cout << "[RTypeServerGame] Game loop ended" << std::endl;
}

uint32_t RTypeServerGame::generateGameSeed()
{
    return static_cast<uint32_t>(
        std::chrono::high_resolution_clock::now()
            .time_since_epoch().count()
    );
}

void RTypeServerGame::registerComponents(ecs::World& world)
{
    world.registry.register_component<NetworkReplicated>();
    world.registry.register_component<Transform>();
    world.registry.register_component<Motion>();
    world.registry.register_component<Renderable>();
    world.registry.register_component<PlayerStat>();
    world.registry.register_component<NetRendererID>();
    world.registry.register_component<Enemy>();
    world.registry.register_component<Chrono>();
    world.registry.register_component<BoxCollider>();
    world.registry.register_component<Boss>();
    world.registry.register_component<Tag>();
    world.registry.register_component<Weapon>();
    world.registry.register_component<Damage>();
    world.registry.register_component<Force>();
    world.registry.register_component<Rotator>();
    world.registry.register_component<Bullet>();
}


void RTypeServerGame::generatePlayers(ecs::World& world) {
    ServerNetworkContext& netCtx = world.ctx().get<ServerNetworkContext>();
    float posx = 50.f;
    float posy = 100.f;

    uint8_t i = 0;

    for (; i < netCtx.players.size(); ++i) {
        auto pid = _inbox->getPlayerIDFromEndpoint(netCtx.players[i].udpEndpoint);
        if (!pid) {
            std::cout << "[RTypeServerGame] tryin got crearte from unknown endpoint\n";
            // message received from unkown player
            return;
        }
        ecs::entity e = world.registry.spawn_entity();
        world.registry.emplace_component<Transform>(e, posx, posy, 0.f, 3.f);
        world.registry.emplace_component<Motion>(e, 0.0f, 0.0f, 0.0f, 0.0f, 280.0f, 1.0f);
        world.registry.emplace_component<PlayerStat>(e, netCtx.players[i].pseudo, *pid, true);
        world.registry.emplace_component<Renderable>(e, true);
        world.registry.emplace_component<NetRendererID>(e, static_cast<uint16_t> (ecs::VisualAssetID::Player1));
        world.registry.emplace_component<NetworkReplicated>(e, world.newNetID(), *pid);
        auto& rect = ecs::AssetIDtoPath.at(ecs::VisualAssetID::Player1).rect;
        world.registry.emplace_component<BoxCollider>(e,
            rect.position.x, rect.position.y, rect.size.x, rect.size.y,
        // std::unordered_set<int>{TAG_ENEMY});
        std::unordered_set<int>{TAG_ENEMY, TAG_ENEMY_BULLET, TAG_FORCE, TAG_METEOR});
        world.registry.emplace_component<Health>(e, false, true, 100, 100);
        world.registry.emplace_component<Tag>(e, TAG_PLAYER);
        auto &weapon = world.registry.emplace_component<Weapon>(e, 0.0f, 0.0f);
        auto &damage = world.registry.emplace_component<Damage>(e, 5000);

        std::cout << "[RTypeServerGame] Created player named " << netCtx.players[i].pseudo << " with id " << *pid << std::endl;
        posx -= 300.f;
    }

    auto &gs = world.ctx().emplace<rtype::GameState>();
    gs.playerCount = i;
    gs.playersAlive = i;
    gs.inMenu = true;
}

void RTypeServerGame::addSystems(ecs::World& world) {
    world.add_system<>(ecs::InputStateReceiveSystem);
    world.add_system<Transform, Motion>(GravitySystem);
    world.add_system<>(TransitionSystem);
    world.add_system<Chrono, PlayerStat>(EnemySpawnSystem);
    world.add_system<Transform, Motion, NetRendererID, Weapon, PlayerStat, Health, BoxCollider>(PlayerInputsSystem);
    world.add_system<Transform, Motion, Enemy, PlayerStat, Health, Tag, Bullet, Rotator, Force>(MovementSystem);
    world.add_system<Transform, PlayerStat, Enemy, Tag, Health, Weapon, Force, Boss>(ShootingSystem);
    world.add_system<Transform, Motion, Boss, PlayerStat, Health, NetRendererID, BoxCollider>(BossCombatSystem);
    world.add_system<PlayerStat, Enemy, Transform, BoxCollider, Health, Tag, Damage, Motion>(CollisionSystem);
    world.add_system<Health, Enemy, PlayerStat, Transform, Bullet, Force, Tag>(ExistenceCheckSystem);
    world.add_system<>(GameStateSendSystem);
    world.add_system<>(ecs::SnapshotSendSystem);
    world.add_system<PlayerStat>(HearbeatReceiverSystem);
    world.add_system<PlayerStat>(QuitGameSystem);
    world.add_system<PlayerStat>(EndGameSystem);
}

void RTypeServerGame::setupBasics(ecs::World& world) {
    ecs::entity chronoEntity = world.registry.spawn_entity();
    world.registry.emplace_component<Chrono>(chronoEntity, 0.f);

    ecs::entity playerCountEntity = world.registry.spawn_entity();
    auto & playerStat = world.registry.register_component<PlayerStat>();
    int count = 0;
    for (size_t i = 0; i < playerStat.size(); ++i) {
        if (playerStat[i]) {
            count++;
        }
    }
    world.registry.emplace_component<PlayerCount>(playerCountEntity, count);

    uint32_t seed = generateGameSeed();
    world.ctx().emplace<std::mt19937>(seed);
    world.ctx().emplace<BossSpawnState>();
}

void spawnDummy(ecs::World& world)
{
    // Dummy
    ecs::entity enemy = world.registry.spawn_entity();

    world.registry.emplace_component<Transform>(enemy, -100, -100, 0.f, 3.f);
    world.registry.emplace_component<Motion>(enemy, 0.0f, 0.0f, 0.0f, 0.0f, 1000.0f, 1.0f);
    world.registry.emplace_component<Renderable>(enemy, true);
    world.registry.emplace_component<NetRendererID>(enemy, static_cast<uint16_t> (ecs::VisualAssetID::EnemyBasic));
    world.registry.emplace_component<NetworkReplicated>(enemy,  world.newNetID(), 0XFFFFFF);
    world.registry.emplace_component<Enemy>(enemy, EnemyType::Dummy, 200, 0, -1);
    auto& rect = ecs::AssetIDtoPath.at(ecs::VisualAssetID::EnemyBasic).rect;
    world.registry.emplace_component<BoxCollider>(enemy, rect.position.x, rect.position.y, rect.size.x, rect.size.y);
    world.registry.emplace_component<Health>(enemy, false, true, 50, 50);
}

void RTypeServerGame::initializeGame(ecs::World& world, bool isServer) {
    std::cout << "[RTypeServerGame] Initializing game (isServer=" << isServer << ")..." << std::endl;
    registerComponents(world);
    generatePlayers(world);
    setupBasics(world);

    addSystems(world);
    std::cout << "[RTypeServerGame] Game initialized" << std::endl;
}
