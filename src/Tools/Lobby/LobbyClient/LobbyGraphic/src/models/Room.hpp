/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** Room
*/

#pragma once

#include <QString>
#include <QStringList>

struct Room {
    QString name;
    QStringList players;
    int maxPlayers;
    
    Room() : maxPlayers(4) {}
    
    Room(const QString &n, int max = 4)
        : name(n), maxPlayers(max) {}
    
    int playerCount() const { return players.size(); }
    bool isFull() const { return playerCount() >= maxPlayers; }
    
    void addPlayer(const QString &playerName) {
        if (!isFull() && !players.contains(playerName)) {
            players.append(playerName);
        }
    }
    void removePlayer(const QString &playerName) {
        players.removeAll(playerName);
    }
};
