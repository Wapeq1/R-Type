#include "FlappyClientGame.hpp"
#include "../../../Engine/engine_core/ECS/Components/Motion.hpp"
#include "../../../Engine/engine_core/ECS/Components/Player.hpp"
#include "../../../Engine/engine_core/ECS/Components/PlayerStat.hpp"
#include "../../../Engine/engine_core/ECS/Components/Camera.hpp"
#include "../../../Engine/engine_core/ECS/Components/NetRendererID.hpp"
#include "../../../Engine/engine_core/ECS/Components/Text.hpp"
#include "../../../Engine/engine_core/ECS/InputsHandler/InputManager.hpp"
#include "../../../Engine/engine_core/ECS/Systems/GravitySystem.hpp"
#include "../../../Engine/engine_core/ECS/Systems/CameraUpdateSystem.hpp"
#include "../../../Engine/engine_core/ECS/Systems/SnapshotReceiveSystem.hpp"
#include "../../../Engine/engine_core/ECS/Systems/InputStateSendSystem.hpp"

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <vector>
#include <array>
#include <sstream>
#include <limits>

namespace flappy {

    constexpr float WORLD_WIDTH = 800.f;
    constexpr float HALF_WORLD_HEIGHT = 500.f;
    constexpr float GROUND_HEIGHT = 80.f;

    struct GameState {
        bool started = false;
        bool gameOver = false;
        float gsSendTimer = 0.f;
        float gsSendDelay = 1.f;

        bool resetRequested = false;
        bool useNight = false;
        float spawnTimer = 0.f;
        float spawnInterval = 2.35f;
        unsigned int playersAlive = 1;
    };

    void flappyTextureSystem(ecs::World& w, const float /*dt*/,ecs::sparse_array<Texture>& texs) {

        for (size_t i = 0; i < texs.size(); ++i) {
            if (!texs[i])
                continue;

            if (texs[i]->loaded == true)
                continue;
            auto id = static_cast<flappy::VisualAssetID>(texs[i]->texture_id);

            const auto& info = AssetIDtoPath.at(id);
            texs[i]->texture_path = info.path;
            texs[i]->rect = info.rect;
            texs[i]->loaded = true;
        }
    }


    void displayPlayersPseudo(ecs::World& w, const float /*dt*/,
        ecs::sparse_array<Transform>& tarr,
        ecs::sparse_array<PlayerStat>& plys,
        ecs::sparse_array<Text>& texts)
    {
        for (size_t i = 0; i < plys.size(); ++i) {
            if (texts[i] || !plys[i] || !tarr[i])
                continue;
            w.registry.add_component<Text>(
                w.registry.entity_from_index(i),
                ECS_COMPAT_INIT(
                    Text,
                    0.f, -70.f, 1, "./src/Games/flappy/assets/fonts/SuperPixel.ttf",
                    plys[i]->pseudo, 30, sf::Color::Red, 100, nullptr));
        }
    }

    uint32_t generateGameSeed()
    {
        return static_cast<uint32_t>(
            std::chrono::high_resolution_clock::now()
                .time_since_epoch().count()
        );
    }

    void hideOtherPlayersInput(ecs::World& w, const float /*dt*/,
        ecs::sparse_array<Renderable>& renders,
        ecs::sparse_array<PlayerStat>& plys)
    {
        auto& cltInfo = w.ctx().get<ClientOwnInfo>();

        if (w.npt().wasPressed(1, ecs::KeyCode::Key_H)) {
            for (size_t i = 0; i < plys.size(); ++i) {
                if (!renders[i] || !plys[i] || plys[i]->ownedBy == cltInfo.ID)
                    continue;

                renders[i]->toDraw = !renders[i]->toDraw;
            }
        }
    }

    void GameStateReceiveSystem(ecs::World& w, const float /*dt*/) {
        auto& netCtx = w.ctx().get<ClientNetworkContext>();
        GameState &gs = w.ctx().get<GameState>();
        auto& inbox = w.networkInbox();

        while (auto opt = inbox.queues[MSG_STARTED].pop()) {
            std::cout << "Received state gmae message\n";
            auto& msg = *opt;

            size_t offset = 0;
            
            net::read(msg.data, offset, gs.started);
            
            std::cout << "game started state now is " << gs.started << std::endl; 
        }

        // send ack
    }


} // namespace flappy

FlappyClientGame::~FlappyClientGame() {
    stop();
}

void FlappyClientGame::start(
    NetworkClient* ntwClient,
    asio::ip::udp::endpoint serverEndpoint,
    bool isServer)
{
    if (_running.load()) {
        std::cerr << "[FlappyClientGame] Game is already running!" << std::endl;
        return;
    }
    
    std::cout << "[FlappyClientGame] Starting game" << std::endl;

    _running = true;
    runGameLoop(ntwClient, serverEndpoint, isServer);
}

void FlappyClientGame::stop() {
    if (!_running.load()) {
        return;
    }
    
    std::cout << "[FlappyClientGame] Stopping game..." << std::endl;
    _running = false;
    if (_music) {
        _music->stop();
        _music.reset();
    }
    
    if (_gameThread.joinable()) {
        _gameThread.join();
    }
    
    std::cout << "[FlappyClientGame] Game stopped" << std::endl;
}

void FlappyClientGame::handleUDPMessage(const Message& msg, const asio::ip::udp::endpoint& sender) {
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


bool FlappyClientGame::isRunning() const {
    return _running.load();
}

void FlappyClientGame::runGameLoop(NetworkClient* ntwClient, asio::ip::udp::endpoint serverEndpoint, bool isServer) {
    std::cout << "[FlappyClientGame] Game loop starting (isServer=" << isServer << ")..." << std::endl;
    
    // Create ECS world
    ecs::Engine engine;
    ecs::World &world = engine.create_world(!isServer, 700, 1000);

    ClientNetworkContext &netCtx = world.ctx().emplace<ClientNetworkContext>();
    netCtx.ntwClient = ntwClient;
    netCtx.serverEndpoint = serverEndpoint;
    netCtx.isServer = isServer;

    // stores inbox so the handleUDPMessage method can store user messages
    _inbox = &world.networkInbox();

    _inbox->addPlayerIDFromEndpoint(serverEndpoint);
    
    // Initialize the game
    initializeGame(world, isServer);
    engine.run(world);

    // setd inbox to null to make sure rcv method doesnt stores messages to a dead pointer
    _inbox = nullptr;

    std::cout << "[FlappyClientGame] Game loop ended" << std::endl;
}

void FlappyClientGame::spawnFlappyBG(ecs::World& w)
{
    ecs::entity bg = w.registry.spawn_entity();

    w.registry.add_component<Renderable>(bg, ECS_COMPAT_INIT(Renderable, true));
    w.registry.add_component<Transform>(bg, ECS_COMPAT_INIT(Transform, 0.f, 0.f, 0.f, 2.5f));
    flappy::VisualAssetID rid = flappy::VisualAssetID::BackgroundDay;
    w.registry.add_component<Texture>(
        bg,
        ECS_COMPAT_INIT(Texture, static_cast<uint16_t>(rid), flappy::AssetIDtoPath.at(rid).path));

    ecs::entity ground = w.registry.spawn_entity();

    w.registry.add_component<Renderable>(ground, ECS_COMPAT_INIT(Renderable, true));
    w.registry.add_component<Transform>(
        ground,
        ECS_COMPAT_INIT(
            Transform,
            0.f,
            flappy::HALF_WORLD_HEIGHT - (flappy::GROUND_HEIGHT / 2),
            0.f,
            2.2f));
    rid = flappy::VisualAssetID::Ground;
    w.registry.add_component<Texture>(
        ground,
        ECS_COMPAT_INIT(Texture, static_cast<uint16_t>(rid), flappy::AssetIDtoPath.at(rid).path));
}

void FlappyClientGame::initializeGame(ecs::World& world, bool isServer) {
    std::cout << "[FlappyClientGame] Initializing game (isServer=" << isServer << ")..." << std::endl;


    // kept to later play the flappy bird music
    if (!isServer) {
        // _music = std::make_unique<sf::Music>();
        // const char* musicPath = "./src/Games/rtype/assets/space_quest_looped_section.ogg";
        // if (_music->openFromFile(musicPath)) {
        //     _music->setLooping(true);
        //     _music->play();
        // } else {
        //     std::cerr << "[FlappyClientGame] Failed to load music: " << musicPath << std::endl;
        //     _music.reset();
        // }
    }

    world.registry.register_component<Transform>();
    world.registry.register_component<PlayerStat>();
    world.registry.register_component<Texture>();
    world.registry.register_component<Text>();

    world.ctx().emplace<ClientOwnInfo>();
    world.ctx().emplace<flappy::GameState>();

    ecs::entity c = world.registry.spawn_entity();
    const float viewWidth = 700.f;
    const float viewHeight = 1000.f;
    world.registry.emplace_component<Camera>(c, viewWidth, viewHeight, 0.f, 0.f, 0.f, 1.f);

    spawnFlappyBG(world);

	world.add_system<>(ecs::InputStateSendSystem);
    
    world.add_system<Transform, PlayerStat, Text>(flappy::displayPlayersPseudo);
    world.add_system<Renderable, PlayerStat>(flappy::hideOtherPlayersInput);
    world.add_system<>(flappy::GameStateReceiveSystem);
    world.add_system<Texture>(ecs::SnapshotReceiveSystem);
    world.add_system<Texture>(flappy::flappyTextureSystem);

    std::cout << "[FlappyClientGame] Game initialized" << std::endl;
}
