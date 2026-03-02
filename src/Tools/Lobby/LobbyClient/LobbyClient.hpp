/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** LobbyClient
*/

#pragma once

#include <vector>
#include <string>
#include <stdbool.h>
#include <map>
#include <functional>
#include <mutex>
#include <atomic>
#include "../Utils/Enums.hpp"
#include "../Utils/Error/Error.hpp"

namespace LobbyUtils {
    class Error;
}

#include "LobbyGraphic/src/app/Lobby.hpp"
#include "../../Log/Logger.hpp"
#include "../../Log/LoggerEnums.hpp"
#include "../../Network/ClientNetworkService/ClientNetworkService.hpp"

#include "../../Json/json.hpp"
#include <iostream>
#include <stdexcept>

using json = nlohmann::json;

// struct de data
#include "LobbyGraphic/src/models/LobbyStructs.hpp"
struct GameInfo {
    int id;
    std::string name;
};

enum class ServerEventType {
    PRESENCE_CONFIRMED,
    ROOM_JOINED,
    ROOM_CREATED,
    ROOM_UPDATE,
    ROOM_LIST_UPDATE,
    GAME_START,
    CHAT_MESSAGE,
    ERROR_MSG,
    KICKED
    // ...
};

struct ServerEvent {
    ServerEventType type;
    json data;
};

using GameStartCallback = std::function<void(int udpPort, std::string username, int gameID)>;
class LobbyClient {
    public:
        class LobbyClientError : public LobbyUtils::Error {
            public:
                LobbyClientError(Utils::LobbyErrorType type);
                ~LobbyClientError() = default;
        };

        LobbyClient();
        LobbyClient(int port, std::string ip);
        ~LobbyClient() = default;

        void run();
        void runThread();
        void runGraphical();
        void launchClient();
        void sendMessage(const std::string &msg);

        void treatInputs();

        void setPort(int port);
        int getPort() const;
        void setIP(std::string ip);
        std::string getIP() const;

        void onGameStart(GameStartCallback cb);

        // Getters Thread-Safe pour l'UI
        std::vector<RoomInfo> getRooms() const;
        RoomInfo getCurrentRoom() const;
        bool isInRoom() const;
        int getUdpPort() const;

        void shutdown();
        void command_handler(std::string cmd, std::vector<std::string> args);
        void send_presence(std::string username);
        void send_games_list_request();
        void send_room_creation(int max_players, std::string room_name, int game_id);
        void send_roomlist_request();
        void send_join_room_request(std::string room_id);
        void send_leave_room_request();
        void send_ready_status(bool isReady);
        void send_assets_status();
        void send_game_start_request();
        void send_chat_message(const std::string &message);
        void send_liveness_ping();
        void send_kick_request(std::string pseudo);

        std::vector<ServerEvent> popServerEvents();

    private:
        std::string _ip;
        int _port;
        Lobby _graphic;
        NetworkClient _network;
        std::thread _thread;
        std::mutex _mutex;
        std::atomic<bool> _threadRunning;

        GameStartCallback _onGameStart;

        // int _clientID;
        std::string _username;
        bool _ready_state;

        // --- Ajouts pour la Réception ---
        void initServerHandlers();
        void receiveLoop();

        // Map des handlers serveur
        std::map<int, std::function<void(const json&)>> _serverHandlers;

        // Données locales protégées
        mutable std::mutex _dataMutex;
        std::vector<RoomInfo> _availableRooms;
        std::vector<GameInfo> _availableGames;
        RoomInfo _currentRoom;
        bool _inRoomStatus = false;
        int _gameUdpPort = 0;

        // Handlers RFC (0x20 - 0x2D)
        void handlePresenceAck(const json &payload);
        void handleGamesList(const json &payload);
        void handleRoomsList(const json &payload);
        void handleRoomCreated(const json &payload);
        void handleRoomUpdate(const json &payload);
        void handleJoinRoomAck(const json &payload);
        void handleLeaveRoomAck(const json &payload);
        void handleAssetsRequest(const json &payload);
        void handleSendAssets(const json &payload);
        void handleGameStart(const json &payload);
        void handleChatMessage(const json &payload);
        void handleQuitAck(const json &payload);
        void handleLiveAck(const json &payload);
        void handleError(const json &payload);
        void handleKickNotification(const json &payload);

        // Network->Graphic
        std::mutex _eventMutex;
        std::vector<ServerEvent> _eventQueue;
        void pushEvent(ServerEventType type, const json &data = {});
};
