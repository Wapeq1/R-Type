/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** LobbyClient
*/

#include "LobbyClient.hpp"
#include <iostream>
#include <thread>
#include <chrono>

LobbyClient::LobbyClient() {}

LobbyClient::LobbyClient(int port, std::string ip)
{
    _ready_state = false;
    _inRoomStatus = false;
    _gameUdpPort = 0;

    try {
        // System::Logger::instance().log(LogType::PARSING_DONE);
        setPort(port);
        setIP(ip);
    } catch (LobbyClient::LobbyClientError &e) {
        // System::Logger::instance().log(LogType::PARSING_FAILED);
        throw LobbyClient::LobbyClientError(Utils::LobbyErrorType::A);
    }
}

LobbyClient::LobbyClientError::LobbyClientError(Utils::LobbyErrorType type) : Error(type) {
}

void LobbyClient::setPort(int port)
{
    _port = port;
}

int LobbyClient::getPort() const
{
    return _port;
}

void LobbyClient::setIP(std::string ip)
{
    _ip = ip;
}

std::string LobbyClient::getIP() const
{
    return _ip;
}

void LobbyClient::runGraphical() {
    _graphic.setClient(this);
    _graphic.run();
}

void LobbyClient::runThread() {
    _threadRunning = true;
    _thread = std::thread(&LobbyClient::launchClient, this);
}

void LobbyClient::launchClient() {
    initServerHandlers();
    _network.connectTCP(_ip, _port);

    std::thread receptionThread([this]() {
        receiveLoop();
    });
    receptionThread.detach();

    while (_threadRunning) {
        treatInputs();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void LobbyClient::pushEvent(ServerEventType type, const json &data) {
    std::lock_guard<std::mutex> lock(_eventMutex);
    _eventQueue.push_back({type, data});
}

std::vector<ServerEvent> LobbyClient::popServerEvents() {
    std::lock_guard<std::mutex> lock(_eventMutex);
    std::vector<ServerEvent> events = _eventQueue;
    _eventQueue.clear();
    return events;
}

void LobbyClient::receiveLoop() {
    Message msg;

    while (_threadRunning) {
        if (!_network.recvTCP(msg)) {
            std::cerr << "[Network] Connection lost or read error." << std::endl;
            // On peut break ou gérer la deco ici
            break;
        }

        if (msg.payload.empty()) continue;

        int cmdId = static_cast<int>(msg.payload[0]);
        std::string jsonStr;
        if (msg.payload.size() > 1) {
            jsonStr = std::string(msg.payload.begin() + 1, msg.payload.end());
        }

        std::cout << "[LobbyClient] Received Packet -> ID: 0x" << std::hex << cmdId << std::dec 
                  << " | Size: " << msg.payload.size() 
                  << " bytes | Payload: " << (jsonStr.empty() ? "(empty)" : jsonStr) 
                  << std::endl;

        if (_serverHandlers.find(cmdId) != _serverHandlers.end()) {
            try {
                json j = jsonStr.empty() ? json({}) : json::parse(jsonStr);
                _serverHandlers[cmdId](j);
            } catch (const json::parse_error &e) {
                std::cerr << "[LobbyClient] JSON Parse Error: " << e.what() << std::endl;
            }
        } else {
            std::cout << "[LobbyClient] Unknown Packet ID: " << cmdId << std::endl;
        }
    }
}

void LobbyClient::initServerHandlers() {
    _serverHandlers[0x20] = [this](const json &j) { handlePresenceAck(j); };
    _serverHandlers[0x21] = [this](const json &j) { handleGamesList(j); };
    _serverHandlers[0x22] = [this](const json &j) { handleRoomsList(j); };
    _serverHandlers[0x23] = [this](const json &j) { handleRoomCreated(j); };
    _serverHandlers[0x24] = [this](const json &j) { handleRoomUpdate(j); };
    _serverHandlers[0x25] = [this](const json &j) { handleJoinRoomAck(j); };
    _serverHandlers[0x26] = [this](const json &j) { handleLeaveRoomAck(j); };
    _serverHandlers[0x27] = [this](const json &j) { handleKickNotification(j); };
    _serverHandlers[0x28] = [this](const json &j) { handleSendAssets(j); };
    _serverHandlers[0x29] = [this](const json &j) { handleGameStart(j); };
    _serverHandlers[0x2A] = [this](const json &j) { handleChatMessage(j); };
    _serverHandlers[0x0B] = [this](const json &j) { handleQuitAck(j); };
    _serverHandlers[0x2C] = [this](const json &j) { handleLiveAck(j); };
    _serverHandlers[0x2D] = [this](const json &j) { handleError(j); };
}

// --- HANDLERS IMPLEMENTATION ---
void LobbyClient::handlePresenceAck(const json &payload) {
    std::cout << "[LobbyClient] Login successful as " << payload.value("pseudo", "Unknown") << std::endl;
    pushEvent(ServerEventType::PRESENCE_CONFIRMED, payload);}

void LobbyClient::handleGamesList(const json &payload) {
    std::lock_guard<std::mutex> lock(_dataMutex);
    _availableGames.clear();
    if (payload.contains("games")) {
        for (const auto &g : payload["games"]) {
            _availableGames.push_back({ g.value("id", 0), g.value("name", "Unknown") });
        }
    }
    std::cout << "[LobbyClient] Games list updated." << std::endl;
}

void LobbyClient::handleRoomsList(const json &payload) {
    std::lock_guard<std::mutex> lock(_dataMutex);
    _availableRooms.clear();
    if (payload.contains("rooms")) {
        for (const auto &r : payload["rooms"]) {
            RoomInfo room;
            room.id = r.value("room_id", "0");
            room.name = r.value("name", "Unknown");
            // room.gameId = r.value("game_id", 0);
            room.maxPlayers = r.value("max", 4);
            room.currentPlayerCount = r.value("players", 0); 
            _availableRooms.push_back(room);
        }
    }

    pushEvent(ServerEventType::ROOM_LIST_UPDATE, payload);

    std::cout << "[LobbyClient] Rooms list updated." << std::endl;
}

void LobbyClient::handleRoomCreated(const json &payload) {
    std::cout << "[LobbyClient] Room Created: " << payload.value("lobby_name", "Unknown") << std::endl;

    pushEvent(ServerEventType::ROOM_CREATED, payload);
}

void LobbyClient::handleRoomUpdate(const json &payload) {
    std::lock_guard<std::mutex> lock(_dataMutex);
    _currentRoom.id = payload.value("room_id", _currentRoom.id);
    _currentRoom.name = payload.value("lobby_name", _currentRoom.name);
    _currentRoom.gameId = payload.value("game_id", _currentRoom.gameId);
    _currentRoom.maxPlayers = payload.value("max_players", _currentRoom.maxPlayers);

    _currentRoom.players.clear();
    if (payload.contains("players") && payload["players"].is_array()) {
        for (const auto &p : payload["players"]) {
            PlayerInfo pi;
            pi.pseudo = p.value("pseudo", "Unknown");
            pi.isReady = p.value("ready", false);
            pi.isOwner = p.value("is_owner", false);
            _currentRoom.players.push_back(pi);
        }
    }
    _currentRoom.currentPlayerCount = _currentRoom.players.size();

    pushEvent(ServerEventType::ROOM_UPDATE, payload);

    std::cout << "[LobbyClient] Current Room Players Updated: " << _currentRoom.currentPlayerCount << " players." << std::endl;
    std::cout << "[LobbyClient] Room Updated." << std::endl;
}

void LobbyClient::handleJoinRoomAck(const json &payload) {
    std::lock_guard<std::mutex> lock(_dataMutex);
    _inRoomStatus = true;

    pushEvent(ServerEventType::ROOM_JOINED);

    std::cout << "[LobbyClient] Joined Room." << std::endl;
}

void LobbyClient::handleLeaveRoomAck(const json &payload) {
    std::lock_guard<std::mutex> lock(_dataMutex);
    _inRoomStatus = false;
    _currentRoom = RoomInfo(); 
    std::cout << "[LobbyClient] Left Room." << std::endl;
}

void LobbyClient::handleAssetsRequest(const json &payload) {
    send_assets_status(); 
}

void LobbyClient::handleSendAssets(const json &payload) {
    std::cout << "[LobbyClient] Asset: " << payload.value("filepath", "") << std::endl;
}

void LobbyClient::handleGameStart(const json &payload) {
    std::lock_guard<std::mutex> lock(_dataMutex);
    _gameUdpPort = payload.value("port", 0);

    pushEvent(ServerEventType::GAME_START, payload);

    std::cout << "[LobbyClient] >>> GAME STARTING ON PORT " << _gameUdpPort << " <<<" << std::endl;

    if (_onGameStart) {
        _onGameStart(_gameUdpPort, _username, _currentRoom.gameId);
    }
}

void LobbyClient::handleChatMessage(const json &payload) {
    pushEvent(ServerEventType::CHAT_MESSAGE, payload);

    std::cout << "[DEBUG] Chat Message Payload: " << payload.dump() << std::endl;

    std::cout << "[LobbyClient] [CHAT] " << payload.value("pseudo", "?") << ": " << payload.value("msg", "") << std::endl;
}

void LobbyClient::handleQuitAck(const json &payload) {
    std::cout << "[LobbyClient] Quit Ack." << std::endl;
    _threadRunning = false;
}

void LobbyClient::handleLiveAck(const json &payload) {}

void LobbyClient::handleKickNotification(const json &payload) {
    std::cout << "[LobbyClient] You have been KICKED from the room!" << std::endl;

    std::lock_guard<std::mutex> lock(_dataMutex);
    _inRoomStatus = false;
    _currentRoom = RoomInfo();

    pushEvent(ServerEventType::KICKED, payload);
}

void LobbyClient::handleError(const json &payload) {
    std::cerr << "[LobbyClient] ERROR: " << payload.value("message", "Unknown") << std::endl;
}

// --- GETTERS ---
std::vector<RoomInfo> LobbyClient::getRooms() const {
    std::lock_guard<std::mutex> lock(_dataMutex);
    return _availableRooms;
}

RoomInfo LobbyClient::getCurrentRoom() const {
    std::lock_guard<std::mutex> lock(_dataMutex);
    return _currentRoom;
}

bool LobbyClient::isInRoom() const {
    std::lock_guard<std::mutex> lock(_dataMutex);
    return _inRoomStatus;
}

int LobbyClient::getUdpPort() const {
    std::lock_guard<std::mutex> lock(_dataMutex);
    return _gameUdpPort;
}


void LobbyClient::treatInputs() {
    std::vector<std::string> output = _graphic.getCommand();
    if (output.empty())
        return;

    // // --- DEBUT AFFICHAGE DEBUG ---
    // std::cout << "[DEBUG] Full command to send (" << output.size() << " parts): ";
    // for (const auto &arg : output) {
    //     std::cout << "[" << arg << "] "; // J'ajoute des crochets pour bien voir les séparations
    // }
    // std::cout << std::endl;
    // // --- FIN AFFICHAGE DEBUG ---

    std::string cmd = output[0];
    command_handler(cmd, output);
}

void LobbyClient::sendMessage(const std::string &text) {
    std::lock_guard<std::mutex> lock(_mutex);
    Message message;

    for (int i = 0; i < text.length(); i++)
        message.payload.push_back(static_cast<uint8_t>(text[i]));
    std::cout << "[LobbyClient] Sending Packet -> Size: " << message.payload.size() << " bytes | Payload: " << text << std::endl;
    _network.sendTCP(message);
}

void LobbyClient::run()
{
    try {
        // System::Logger::instance().log(LogType::LobbyClient_STARTED);
        runThread();
        runGraphical();
        _thread.join();
        // System::Logger::instance().log(LogType::LobbyClient_STOPPED);
    } catch (LobbyClient::LobbyClientError &e) {
        // System::Logger::instance().log(LogType::LobbyClient_RUNNING_FAILED);
        throw LobbyClient::LobbyClientError(Utils::LobbyErrorType::A);
    }
}

void LobbyClient::onGameStart(GameStartCallback cb) {
    _onGameStart = cb;
    std::cout << "[LobbyClient] Game Start callback set." << std::endl;
}

void LobbyClient::command_handler(std::string cmd, std::vector<std::string> args) {
    std::unordered_map<std::string, std::function<void(std::vector<std::string>)>> command_map = {
        {"SHUTDOWN", [this](std::vector<std::string> args) { shutdown(); }},
        {"PRESENCE", [this](std::vector<std::string> args) { send_presence(args[1]); }},
        {"GAMES_LIST", [this](std::vector<std::string> args) { send_games_list_request(); }},
        {"ROOM_CREATION", [this](std::vector<std::string> args) {
            if (args.size() < 4) {
                std::cerr << "[LobbyClient] Error: ROOM_CREATION requires 3 arguments (Max, Name, GameID)" << std::endl;
                return;
            }

            try {
                int maxPlayers = std::stoi(args[1]);
                std::string name = args[2];
                int gameId = std::stoi(args[3]);

                send_room_creation(maxPlayers, name, gameId);

            } catch (const std::exception &e) {
                std::cerr << "[LobbyClient] Parsing Error in ROOM_CREATION: " << e.what() << std::endl;
                std::cerr << "Command was: ";
                for (const auto& a : args) std::cerr << a << " ";
                std::cerr << std::endl;
            }
        }},
        {"ROOMS_LIST", [this](std::vector<std::string> args) { send_roomlist_request(); }},
        {"JOIN_ROOM", [this](std::vector<std::string> args) { send_join_room_request(args[1]); }},
        {"LEAVE_ROOM", [this](std::vector<std::string> args) { send_leave_room_request(); }},
        {"READY_STATUS", [this](std::vector<std::string> args) { 
            if (args.size() > 1) {
                bool state = (args[1] == "true");
                send_ready_status(state); 
            }
        }},
        {"ASSETS_STATUS", [this](std::vector<std::string> args) { send_assets_status(); }},
        {"GAME_START", [this](std::vector<std::string> args) { send_game_start_request(); }},
        {"CHAT_MESSAGE", [this](std::vector<std::string> args) {
            if (args.size() < 2) return;

            std::string full_message;
            for (size_t i = 1; i < args.size(); ++i) {
                full_message += args[i];
                if (i < args.size() - 1) {
                    full_message += " ";
                }
            }
            send_chat_message(full_message);
        }},
        {"KICK_PLAYER", [this](std::vector<std::string> args) {
            if (args.size() > 1) {
                send_kick_request(args[1]);
            }
        }},
        {"LIVENESS_PING", [this](std::vector<std::string> args) { send_liveness_ping(); }}
    };

    auto it = command_map.find(cmd);
    if (it != command_map.end()) {
        std::cout << "[LobbyClient] Executed command: " << cmd << std::endl;
        it->second(args);
    }
}

void LobbyClient::shutdown() {
std::string packet;
    packet.push_back((char)0x0B);
    sendMessage(packet);

    _threadRunning = false;
}

void LobbyClient::send_presence(std::string username) {
    std::cout << "[LobbyClient] Sending presence for username: " << username << std::endl;
    json j;
    j["pseudo"] = username;

    std::string packet;
    packet.push_back((char)0x01);
    packet += j.dump();

    _username = username;
    std::cout << username << std::endl;
    sendMessage(packet);
}

void LobbyClient::send_games_list_request() {
    std::string packet;
    packet.push_back((char)0x02);
    sendMessage(packet);
}

void LobbyClient::send_room_creation(int max_players, std::string room_name, int game_id) {
    json j;
    j["max_players"] = max_players;
    j["lobby_name"] = room_name;
    j["game_id"] = game_id;

    std::string packet;
    packet.push_back((char)0x03);
    packet += j.dump();
    sendMessage(packet);
}

void LobbyClient::send_roomlist_request() {
    std::string packet;
    packet.push_back((char)0x04);
    sendMessage(packet);
}

void LobbyClient::send_join_room_request(std::string room_id) {

    std::cout << "Sending join room request for room ID: " << room_id << std::endl;
    json j;
    j["room_id"] = room_id; // protocole demande une string

    std::string packet;
    packet.push_back((char)0x05);
    packet += j.dump();
    sendMessage(packet);
}

void LobbyClient::send_leave_room_request() {
    std::string packet;
    packet.push_back((char)0x06);
    sendMessage(packet);
}

void LobbyClient::send_ready_status(bool isReady) {

    _ready_state = isReady;

    json j;
    j["ready"] = _ready_state;

    std::string packet;
    packet.push_back((char)0x07);
    packet += j.dump();
    sendMessage(packet);
}

void LobbyClient::send_assets_status() {
    json j;
    j["status"] = "OK"; // a modifier
    j["missing"] = json::array();

    std::string packet;
    packet.push_back((char)0x08);
    packet += j.dump();
    sendMessage(packet);
}

void LobbyClient::send_game_start_request() {
    std::string packet;
    std::cout << "[LobbyClient] Requesting game start..." << std::endl;
    packet.push_back((char)0x09);
    sendMessage(packet);
}

void LobbyClient::send_chat_message(const std::string &message) {
    json j;
    j["msg"] = message;

    std::string packet;
    packet.push_back((char)0x0A);
    packet += j.dump();
    sendMessage(packet);
}

void LobbyClient::send_liveness_ping() {
    std::string packet;
    packet.push_back((char)0x0B);
    sendMessage(packet);
}

void LobbyClient::send_kick_request(std::string pseudo) {
    std::cout << "[LobbyClient] Sending kick request for: " << pseudo << std::endl;
    
    json j;
    {
        std::lock_guard<std::mutex> lock(_dataMutex);
        j["room_id"] = _currentRoom.id; // On a besoin de l'ID de la room actuelle
    }
    j["pseudo"] = pseudo;

    std::string packet;
    packet.push_back((char)0x0C); // ID défini dans le serveur pour kick
    packet += j.dump();
    sendMessage(packet);
}
