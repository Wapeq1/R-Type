#pragma once

#include "../../Json/json.hpp"
#include "../../Network/ServerNetworkService/ServerNetworkService.hpp"
#include "../Room/Room.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

using json = nlohmann::json;

struct Player {
    std::string pseudo;
    std::shared_ptr<ClientSession> session;
    std::shared_ptr<Room> currentRoom = nullptr;
};

class LobbyServer {
    public:
        explicit LobbyServer(NetworkServer &server);
        ~LobbyServer() = default;

        void start();

        private:
        // === Network callbacks ===
        void onClientConnect(std::shared_ptr<ClientSession> session);
        void onClientDisconnect(std::shared_ptr<ClientSession> session);
        void onMessage(const Message &msg, std::shared_ptr<ClientSession> session);

        // === Lobby handlers ===
        void handlePresence(const json &, std::shared_ptr<ClientSession>);
        void handleRequestGamesList(std::shared_ptr<ClientSession>);
        void handleCreateRoom(const json &, std::shared_ptr<ClientSession>);
        void handleRequestRoomsList(std::shared_ptr<ClientSession>);
        void handleJoinRoom(const json &, std::shared_ptr<ClientSession>);
        void handleLeaveRoom(std::shared_ptr<ClientSession>);
        void handleKickPlayer(const json&, std::shared_ptr<ClientSession>);
        void handleQuit(std::shared_ptr<ClientSession>);

        // === Helpers ===
        void createDefaultRoom();
        std::shared_ptr<Player> getPlayer(std::shared_ptr<ClientSession>);
        std::shared_ptr<Room> getRoom(const std::string &roomId);

        void sendJson(std::shared_ptr<ClientSession>, int msgId, const json &);
        void sendError(std::shared_ptr<ClientSession>, int code, const std::string &);

    private:
        NetworkServer &_server;

        std::unordered_map<std::shared_ptr<ClientSession>, std::shared_ptr<Player>>
            _players;
        std::vector<std::shared_ptr<Room>> _rooms;

        struct GameInfo {
            int id;
            std::string name;
            std::vector<std::string> assets;
        };

        std::vector<GameInfo> _games = {
            {1, "R-Type Classic", {"sprites/r-typesheet42.gif", "audio/shoot.wav"}}};

        int _nextUdpPort = 9100;
        std::function<void(std::string, int)> _onGameStart;
};
