/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** LobbyController Implementation
*/

#include "LobbyController.hpp"
#include <QDebug>
#include <iostream>

LobbyController::LobbyController(QObject *parent)
    : QObject(parent)
    , currentRoomName("")
    , playerReady(false)
    , _client(nullptr)
{
    _pollTimer = new QTimer(this);
    connect(_pollTimer, &QTimer::timeout, this, &LobbyController::processServerEvents);
    _pollTimer->start(50);
}

void LobbyController::setClient(LobbyClient *client) {
    _client = client;
}

void LobbyController::shutdown() {
    qDebug() << "[LobbyController] GUI stopped - pushing SHUTDOWN token";
    _commands.push("SHUTDOWN");
}

void LobbyController::processServerEvents() {
    if (!_client) return;

    auto events = _client->popServerEvents();

    for (const auto &event : events) {
        switch (event.type) {
            case ServerEventType::ROOM_JOINED: {
                RoomInfo info = _client->getCurrentRoom();
                currentRoomName = QString::fromStdString(info.name);
                playerReady = false;

                emit roomJoined(currentRoomName);
                emit roomInfoUpdated(info);
                break;
            }

            case ServerEventType::ROOM_UPDATE: {
                RoomInfo info = _client->getCurrentRoom();

                if (!info.name.empty()) {
                    currentRoomName = QString::fromStdString(info.name);
                }

                for (const auto &p : info.players) {
                    if (p.pseudo == _playerName.toStdString()) {
                        if (playerReady != p.isReady) {
                            playerReady = p.isReady;
                            emit readyStatusChanged(playerReady);
                        }
                        break;
                    }
                }
                emit roomInfoUpdated(info);
                break;
            }

            case ServerEventType::ROOM_CREATED: {
                int gameId = event.data.value("game_id", 0);
                std::string roomId = event.data.value("room_id", "");
                std::string roomName = event.data.value("lobby_name", "");

                qDebug() << "[LobbyController] Room Created Event. ID:" << QString::fromStdString(roomId) 
                        << " Name:" << QString::fromStdString(roomName)
                        << " GameID:" << QString::number(gameId);

                if (!_pendingCreationName.empty()) {

                    if (!roomId.empty() || (!roomName.empty() && roomName == _pendingCreationName)) {

                        qDebug() << " -> It matches my pending request! Auto-joining...";

                        if (!roomId.empty()) {
                            joinRoom(QString::fromStdString(roomId));
                        } else {
                            joinRoom(QString::fromStdString(_pendingCreationName));
                        }

                        _pendingCreationName = "";
                    }
                }

                requestRoomList();
                break;
            }

            case ServerEventType::ROOM_LIST_UPDATE:
                std::cout << "[LobbyController] Emitting roomListUpdated signal." << std::endl;
                emit roomListUpdated(_client->getRooms());
                break;

            case ServerEventType::GAME_START:
                _pollTimer->stop();
                emit gameStarted(event.data.value("port", 0));
                break;

            case ServerEventType::CHAT_MESSAGE: {
                std::cout << event.data.dump() << std::endl;

                std::string sender = event.data.value("pseudo", "Unknown");
                std::string msg = event.data.value("msg", "");

                emit chatMessageReceived(QString::fromStdString(sender), QString::fromStdString(msg));
                break;
            }

            case ServerEventType::PRESENCE_CONFIRMED:
                qDebug() << "[LobbyController] Presence confirmed by server";
                emit presenceConfirmed();
                break;

            case ServerEventType::KICKED: {
                qDebug() << "[LobbyController] Player was kicked from room!";

                currentRoomName = "";
                playerReady = false;

                emit kickedNotification(QString::fromStdString(event.data.value("reason", "kicked")));
                
                emit roomLeft();

                requestRoomList();
                break;
            }

            default: break;
        }
    }
}

RoomInfo LobbyController::getCurrentRoomInfo() const {
    if (!_client) {
        return RoomInfo();
    }
    return _client->getCurrentRoom();
}

void LobbyController::sendChatMessage(const QString &msg) {
    if (msg.isEmpty()) return;

    _commands.push("CHAT_MESSAGE " + msg.toStdString());
}

void LobbyController::requestRoomList() {
    qDebug() << "[LobbyController] Requesting rooms list...";
    _commands.push("ROOMS_LIST");
}

void LobbyController::joinRoom(const QString &roomName) {
    qDebug() << "[LobbyController] Joining room:" << roomName;
    _commands.push("JOIN_ROOM " + roomName.toStdString());
}

void LobbyController::createRoom(std::string name, int maxPlayers, int gameId) {
    _pendingCreationName = name; 

    std::string cmd = "ROOM_CREATION " + std::to_string(maxPlayers) + " " + name + " " + std::to_string(gameId);
    qDebug() << "[LobbyController] Creating room command:" << QString::fromStdString(cmd);
    _commands.push(cmd);
}

void LobbyController::leaveRoom() {
    if (currentRoomName.isEmpty())
        return;
    _commands.push("LEAVE_ROOM");
    qDebug() << "[LobbyController] Leaving room:" << currentRoomName;

    currentRoomName = "";
    playerReady = false;
    emit roomLeft();
}

void LobbyController::toggleReady() {
    std::cout << "[LobbyController] Toggling ready status" << std::endl;
    if (currentRoomName.isEmpty()) return;

    bool nextState = !playerReady;
    _commands.push(std::string("READY_STATUS ")
               + (nextState ? "true" : "false"));

    std::cout << "[LobbyController] Requesting ready status: "
              << (nextState ? "READY" : "NOT READY") << std::endl;
    qDebug() << "[LobbyController] Requesting ready status:" << (nextState ? "READY" : "NOT READY");
}

void LobbyController::presence(std::string playerName) {
    std::cout << "[LobbyController] Setting presence for player: " << playerName << std::endl;
    qDebug() << "[LobbyController] Setting presence for player:" << QString::fromStdString(playerName);
    
    _playerName = QString::fromStdString(playerName);
    _commands.push("PRESENCE " + playerName);
    // joinRoom("DefaultRoom"); // Auto-join main lobby for presence A MODIFIER

    requestRoomList();
}

void LobbyController::kickPlayer(const QString &pseudo) {
    if (pseudo.isEmpty()) return;

    qDebug() << "[LobbyController] Requesting kick for player:" << pseudo;
    _commands.push("KICK_PLAYER " + pseudo.toStdString());
}

std::vector<std::string> LobbyController::getCommand() {
    if (_commands.empty())
        return {};
    std::stringstream ss(_commands.front());
    _commands.pop();

    std::vector<std::string> parsed_command;
    std::string command;

    while (ss >> command)
        parsed_command.push_back(command);
    return parsed_command;
}
