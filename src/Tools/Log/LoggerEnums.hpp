#pragma once

#define LOGGER_ERROR 0
#define LOGGER_WARNING 100
#define LOGGER_DEBUG 200

#define LOGGER_FOLDER "log/"

#define RESET "\033[0m"
#define RED "\033[31m"
#define RED_BOLD "\033[1;31m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN "\033[36m"

namespace System {

    enum class LogMode {
        TERMINAL,
        FILE,
        NONE,
    };

    // renommés pour éviter les conflits windows (ERROR, WARNING, DEBUG)
    enum class LogLevel {
        L_ERROR,
        L_WARNING,
        L_DEBUG,
    };

    enum class LogType {
        /* ---------------------------------- ERROR ---------------------------------
        */
        CORE_RUNNING_FAILED = LOGGER_ERROR,
        PARSING_FAILED,
        LOG_FILE_OPENING_FAILED,
        SERVER_STARTING_FAILED,
        GAME_STARTING_FAILED,
        GRAPHIC_STARTING_FAILED,
        // New detailed network errors for ClientSession
        CLIENT_SESSION_SEND_ERROR,
        CLIENT_SESSION_READ_HEADER_ERROR,
        CLIENT_SESSION_READ_BODY_ERROR,

        /* --------------------------------- WARNING --------------------------------
        */
        ENTITY_SPAWN_FAILED = LOGGER_WARNING,
        ENTITY_DYING_FAILED,
        CLIENT_CONNECTION_FAILED,
        TCP_CONNECT_ERROR,
        UDP_SETUP_ERROR,
        PLAYER_SPAWN_FAILED,
        PLAYER_DYING_FAILED,
        RECEPTION_ERROR,
        SENDING_ERROR,
        SOCKET_CLOSE_ERROR,
        SOCKET_SHUTDOWN_ERROR,
        CRC_ERROR,

        /* ---------------------------------- DEBUG ---------------------------------
        */
        PARSING_DONE = LOGGER_DEBUG,
        ENTITIES_LOADED,
        CORE_STARTED,
        CORE_STOPPED,
        LOG_FILE_OPENED,
        LOG_FILE_CLOSED,
        CLIENT_CONNECTED,
        CLIENT_DISCONNECTED,
        SERVER_FULL,
        SERVER_STARTED,
        SERVER_ENDED,
        MESSAGE_RECEIVED,
        MESSAGE_SENDED,
        PACKET_RECEIVED,
        GAME_STARTED,
        GAME_ENDED,
        GRAPHIC_STARTED,
        GRAPHIC_ENDED,
        ENTITY_SPAWNED,
        ENTITY_DIED,
        PLAYER_SPAWNED,
        PLAYER_DIED,
        // New debug events for ClientSession lifecycle
        CLIENT_SESSION_CREATED,
        CLIENT_SESSION_CLOSED,
        CLIENT_SESSION_MESSAGE_SENT,
        CLIENT_SESSION_MESSAGE_RECEIVED,
    };
} // namespace System
