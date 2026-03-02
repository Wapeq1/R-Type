#pragma once
#include "../../../Tools/Network/ServerNetworkService/ServerNetworkService.hpp"
#include "../../../Tools/Network/NetworkStruct.hpp"
#include "../../../Tools/Lobby/GameInstances/GameInstance.hpp"
#include "../../../Engine/engine_core/ECS/Ecs.hpp"

#include "Components/Boss.hpp"
#include "Systems/MovementSystem.hpp"
#include "Systems/EnemySpawnSystem.hpp"
#include "Systems/CollisionSystem.hpp"
#include "Systems/ExistenceCheckSystem.hpp"
#include "Systems/BossCombatSystem.hpp"
#include "Systems/TagEnum.hpp"
#include "Systems/TransitionSystem.hpp"
#include "Systems/SendGameStateSystem.hpp"
#include "Systems/EndOfGame.hpp"
#include "Components/PlayerCount.hpp"
#include "Systems/ShootingSystem.hpp"
#include "Systems/PlayerInputsSystem.hpp"


#include "../shared/VisualAssetID.hpp"
#include "../shared/Components.hpp"

#include <asio.hpp>
#include <thread>
#include <atomic>
#include <memory>
#include <queue>
#include <mutex>

class RTypeServerGame : public IGameInstance {
public:
    RTypeServerGame() = default;
    ~RTypeServerGame() override;
    
    void start(
        NetworkServer* server,
        const std::vector<PlayerPseudoAndEndpoint>& players,
        bool isServer
    ) override;

    void start(
        NetworkClient* server,
        asio::ip::udp::endpoint serverEndpoint,
        bool isServer
    ) override {return;}

    void stop() override;

    void handleUDPMessage(const Message& msg, const asio::ip::udp::endpoint& sender) override;

    bool isRunning() const override;

private:
    void runGameLoop(NetworkServer* server, std::vector<PlayerPseudoAndEndpoint> players, bool isServer);
    void initializeGame(ecs::World& world, bool isServer);
    void registerComponents(ecs::World& world);
    void generatePlayers(ecs::World& world);
    uint32_t generateGameSeed();
    void addSystems(ecs::World& world);
    void setupBasics(ecs::World& world);

    std::atomic<bool> _running{false};

    // Queue for incoming UDP messages
    ecs::NetworkInbox* _inbox = nullptr;
};