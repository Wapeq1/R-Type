// src/Tools/Log/Logger.cpp

#include "Logger.hpp"
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace System {

Logger::Logger() { _mode = LogMode::NONE; }

Logger::~Logger() { closeLogFile(); }

void Logger::initLogger(LogMode mode) {
    setLogMode(mode);
    initiateMessages();
    removeAllLevelsToDisplay();

    if (getLogMode() == LogMode::FILE) {
        createLogFolder();
        generateLogFilePath();
        openLogFile();
    }
}

void Logger::createLogFolder() {
    std::filesystem::path logDir(LOGGER_FOLDER);

    if (!std::filesystem::exists(logDir)) {
        try {
            std::filesystem::create_directories(logDir);
        } catch (const std::filesystem::filesystem_error &e) {
            std::cerr << "Erreur création dossier log: " << e.what() << std::endl;
        }
    }
}

void Logger::initiateMessages() {
    // === ERROR ===
    _messages[LogType::CORE_RUNNING_FAILED] = "[ERROR] Core running failed.";
    _messages[LogType::PARSING_FAILED] = "[ERROR] Parsing failed.";
    _messages[LogType::LOG_FILE_OPENING_FAILED] =
        "[ERROR] Log file opening failed.";
    _messages[LogType::SERVER_STARTING_FAILED] =
        "[ERROR] Server starting failed.";
    _messages[LogType::GAME_STARTING_FAILED] = "[ERROR] Game starting failed.";
    _messages[LogType::GRAPHIC_STARTING_FAILED] =
        "[ERROR] Graphic starting failed.";
    _messages[LogType::CLIENT_SESSION_SEND_ERROR] =
        "[ERROR] [ClientSession] Send error: {}.";
    _messages[LogType::CLIENT_SESSION_READ_HEADER_ERROR] =
        "[ERROR] [ClientSession] Read header error: {}.";
    _messages[LogType::CLIENT_SESSION_READ_BODY_ERROR] =
        "[ERROR] [ClientSession] Read body error: {}.";

    // === WARNING ===
    _messages[LogType::ENTITY_SPAWN_FAILED] =
        "[WARNING] Failed to spawn entity: {}.";
    _messages[LogType::ENTITY_DYING_FAILED] =
        "[WARNING] Failed to kill entity: {}.";
    _messages[LogType::CLIENT_CONNECTION_FAILED] =
        "[WARNING] Client failed to connect: {}.";
    _messages[LogType::PLAYER_SPAWN_FAILED] =
        "[WARNING] Failed to spawn player: {}.";
    _messages[LogType::PLAYER_DYING_FAILED] =
        "[WARNING] Failed to kill player: {}.";
    _messages[LogType::RECEPTION_ERROR] = "[WARNING] Reception failed : {}.";
    _messages[LogType::SENDING_ERROR] = "[WARNING] Sending failed : {}.";
    _messages[LogType::CRC_ERROR] = "[WARNING] CRC wasn't correct : {}.";
    _messages[LogType::TCP_CONNECT_ERROR] = "[WARNING] TCP Connect failed: {}.";
    _messages[LogType::UDP_SETUP_ERROR] = "[WARNING] UDP Setup failed: {}.";
    _messages[LogType::SOCKET_CLOSE_ERROR] = "[WARNING] Socket close error: {}.";
    _messages[LogType::SOCKET_SHUTDOWN_ERROR] =
        "[WARNING] Socket shutdown error: {}.";

    // === DEBUG ===
    _messages[LogType::PARSING_DONE] = "[DEBUG] Parsing completed.";
    _messages[LogType::ENTITIES_LOADED] = "[DEBUG] Entities loaded: {}.";
    _messages[LogType::LOG_FILE_OPENED] = "[DEBUG] Log file opened.";
    _messages[LogType::LOG_FILE_CLOSED] = "[DEBUG] Log file closed.";
    _messages[LogType::CLIENT_CONNECTED] = "[DEBUG] A new client {} connected.";
    _messages[LogType::CLIENT_DISCONNECTED] = "[DEBUG] A client {} disconnected.";
    _messages[LogType::SERVER_FULL] = "[DEBUG] Server full.";
    _messages[LogType::CORE_STARTED] = "[DEBUG] Core started.";
    _messages[LogType::CORE_STOPPED] = "[DEBUG] Core stopped.";
    _messages[LogType::SERVER_STARTED] = "[DEBUG] Server started.";
    _messages[LogType::SERVER_ENDED] = "[DEBUG] Server ended.";
    _messages[LogType::MESSAGE_RECEIVED] = "[DEBUG] From {} : {}.";
    _messages[LogType::MESSAGE_SENDED] = "[DEBUG] To {} : {}.";
    _messages[LogType::PACKET_RECEIVED] =
        "[DEBUG] Packet received from {}: {} bytes.";
    _messages[LogType::GAME_STARTED] = "[DEBUG] Game started.";
    _messages[LogType::GAME_ENDED] = "[DEBUG] Game ended.";
    _messages[LogType::GRAPHIC_STARTED] = "[DEBUG] Graphic started.";
    _messages[LogType::GRAPHIC_ENDED] = "[DEBUG] Graphic ended.";
    _messages[LogType::ENTITY_SPAWNED] = "[DEBUG] Entity spawned: {}.";
    _messages[LogType::ENTITY_DIED] = "[DEBUG] Entity died: {}.";
    _messages[LogType::PLAYER_SPAWNED] = "[DEBUG] Player spawned: {}.";
    _messages[LogType::PLAYER_DIED] = "[DEBUG] Player died: {}.";
    _messages[LogType::CLIENT_SESSION_CREATED] =
        "[DEBUG] [ClientSession] Session created.";
    _messages[LogType::CLIENT_SESSION_CLOSED] =
        "[DEBUG] [ClientSession] Session closed.";
    _messages[LogType::CLIENT_SESSION_MESSAGE_SENT] =
        "[DEBUG] [ClientSession] Message sent ({} bytes).";
    _messages[LogType::CLIENT_SESSION_MESSAGE_RECEIVED] =
        "[DEBUG] [ClientSession] Message received ({} bytes).";
}

LogMode Logger::getLogMode() const { return _mode; }

void Logger::setLogMode(LogMode mode) { _mode = mode; }

void Logger::addToDisplay(LogLevel level) { _levelsToDisplay.insert(level); }

void Logger::removeToDisplay(LogLevel level) { _levelsToDisplay.erase(level); }

void Logger::addAllLevelsToDisplay() {
    _levelsToDisplay.insert(LogLevel::L_ERROR);
    _levelsToDisplay.insert(LogLevel::L_WARNING);
    _levelsToDisplay.insert(LogLevel::L_DEBUG);
}

void Logger::removeAllLevelsToDisplay() { _levelsToDisplay.clear(); }

std::vector<std::string> Logger::getLogLevels() {
    std::vector<std::string> levels;

    for (auto lvl : _levelsToDisplay) {
        switch (lvl) {
            case LogLevel::L_ERROR:
                levels.emplace_back("ERROR");
                break;
            case LogLevel::L_WARNING:
                levels.emplace_back("WARNING");
                break;
            case LogLevel::L_DEBUG:
                levels.emplace_back("DEBUG");
                break;
        }
    }
    return levels;
}

void Logger::generateLogFilePath() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&t);

    std::ostringstream oss;
    oss << LOGGER_FOLDER << "log_" << std::put_time(&tm, "%Y-%m-%d_%H-%M-%S")
        << ".txt";

    _filePath = oss.str();
}

void Logger::openLogFile() {
    if (_file.is_open())
        return;

    _file.open(_filePath);

    if (_file.is_open())
        log(LogType::LOG_FILE_OPENED);
    else
        log(LogType::LOG_FILE_OPENING_FAILED);
}

void Logger::closeLogFile() {
    if (_file.is_open())
        _file.close();
}

bool Logger::shouldDisplay(LogType type) const {
    int value = static_cast<int>(type);
    LogLevel level;

    if (value <= LOGGER_ERROR)
        level = LogLevel::L_ERROR;
    else if (value <= LOGGER_WARNING)
        level = LogLevel::L_WARNING;
    else
        level = LogLevel::L_DEBUG;

    return _levelsToDisplay.count(level) > 0;
}

bool Logger::isExisting(LogType type) const {
    return _messages.find(type) != _messages.end();
}

} // namespace System
