/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** LobbyController Header
*/

#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <queue>
#include <vector>
#include <string>

#include "../LobbyClient/LobbyClient.hpp"
#include "../models/LobbyStructs.hpp"
#include "../models/Room.hpp"
#include "../models/Player.hpp"

class LobbyController : public QObject {
    Q_OBJECT

    public:
        explicit LobbyController(QObject *parent = nullptr);

        void setClient(LobbyClient *client);
        void shutdown();

        // Actions du joueur
        void joinRoom(const QString &roomName);
        void createRoom(std::string name, int maxPlayers, int gameId);
        void leaveRoom();
        void toggleReady();
        void presence(std::string playerName);
        void kickPlayer(const QString &pseudo);
        
        // Getters
        QString getCurrentRoomName() const { return currentRoomName; }
        RoomInfo getCurrentRoomInfo() const;
        bool isInRoom() const { return !currentRoomName.isEmpty(); }
        bool isPlayerReady() const { return playerReady; }

        void requestRoomList();

        std::vector<std::string> getCommand();

        void setPlayerName(const QString &name) { _playerName = name; }
        QString getPlayerName() const { return _playerName; }

    signals:
        void presenceConfirmed();
        void connectionFailed(const QString &reason);
        void roomJoined(const QString &roomName);
        void roomLeft();
        void readyStatusChanged(bool isReady);

        void roomInfoUpdated(const RoomInfo &info);
        void roomListUpdated(const std::vector<RoomInfo> &rooms);
        void gameStarted(int port);

        void chatMessageReceived(const QString &sender, const QString &message);
        void kickedNotification(const QString &reason);

    public slots:
        void sendChatMessage(const QString &msg);

    private slots:
        void processServerEvents();

    private:

    
        std::queue<std::string> _commands;
        std::string _pendingCreationName;
        QString currentRoomName;
        bool playerReady;
        QString _playerName;

        LobbyClient *_client = nullptr;
        QTimer *_pollTimer;
};
