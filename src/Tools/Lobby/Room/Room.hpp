#pragma once

#include "../../Json/json.hpp"
#include "../../Network/ServerNetworkService/ServerNetworkService.hpp"
#include "../GameInstances/GameInstance.hpp"
#include <memory>
#include <string>
#include <vector>
#include <thread>
#include <functional>

using json = nlohmann::json;

struct RoomPlayer {
    std::string pseudo;
    bool ready = false;
    std::shared_ptr<ClientSession> session;
    asio::ip::udp::endpoint udpEndpoint;  // Add this
    bool udpConnected = false;  // Track if UDP is established
};

class Room {
    public:
        Room(int udpPort,
            const std::string &roomId,
            const std::string &lobbyName,
            int gameId,
            int maxPlayers);

        ~Room();

        // === Getters ===
        int getUdpPort() const;
        std::string getId() const;
        std::string getLobbyName() const;
        int getGameId() const;
        int getMaxPlayers() const;
        int getPlayerCount() const;
        std::shared_ptr<RoomPlayer> getPlayerByPseudo(const std::string& pseudo);
        bool isGameStarted() const;

        void setOnGameStart(std::function<void(std::string, int)> onGameStart);

        // === Player lifecycle (appelé par le serveur central) ===
        bool addPlayer(std::shared_ptr<ClientSession> session, const std::string &pseudo);
        void removePlayer(std::shared_ptr<ClientSession> session);
        bool isOwner(std::shared_ptr<ClientSession> session) const;

        // === Message routing (appelé par GameServer) ===
        void handlePresence(const json &payload,
                            std::shared_ptr<ClientSession> session);
        void handleReadyStatus(const json &payload,
                            std::shared_ptr<ClientSession> session);
        void handleChatMessage(const json &payload,
                            std::shared_ptr<ClientSession> session);
        void handleAssetsStatus(const json &payload,
                                std::shared_ptr<ClientSession> session);
        void handleLeaveRoom(std::shared_ptr<ClientSession> session);
        void handleGameStartOk(std::shared_ptr<ClientSession> session);
        void handleLive(std::shared_ptr<ClientSession> session);

        void sendRoomState();

    private:
        // === Helpers ===
        std::shared_ptr<RoomPlayer> getPlayer(std::shared_ptr<ClientSession> session);
        void broadcast(int msgId, const json &payload,
                    std::shared_ptr<ClientSession> exclude = nullptr);
        void sendJson(std::shared_ptr<ClientSession> session, int msgId,
                    const json &payload);
        void sendError(std::shared_ptr<ClientSession> session, int code,
                    const std::string &message);

        void startGame();
        void handleUDPMessage(const Message& msg, const asio::ip::udp::endpoint& endpoint);
        void handleUDPHandshake(const Message& msg, const asio::ip::udp::endpoint& endpoint);
        
        void runGameLoop();

        int _udpPort;
        std::string _roomId;
        std::string _lobbyName;
        int _gameId;
        int _maxPlayers;

        std::shared_ptr<RoomPlayer> _owner;

        bool _gameStarted = false;
        bool _gameRunning = false;
        
        NetworkServer _gameServer;

        std::mutex _udpHandshakeMutex;
        std::vector<std::shared_ptr<RoomPlayer>> _players;
        unsigned int _playerConnectedToUdp;

        std::function<void(std::string, int)> _onGameStart;
        std::unique_ptr<IGameInstance> _gameInstance;
        std::thread _gameThread;
};
