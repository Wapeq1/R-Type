/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** Player
*/

#pragma once

#include <QString>

struct Player {
    QString name;
    QString id;
    bool isReady;
    
    Player() : isReady(false) {}
    
    Player(const QString &n, const QString &playerId = "")
        : name(n), id(playerId), isReady(false) {}
};
