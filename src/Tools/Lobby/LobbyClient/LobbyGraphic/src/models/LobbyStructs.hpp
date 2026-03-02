/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** LobbyStructs
*/

#pragma once

#include <string>
#include <vector>

struct PlayerInfo {
    std::string pseudo;
    bool isReady;
    bool isOwner;
};

struct RoomInfo {
    std::string id;
    std::string name;
    int gameId;
    int maxPlayers;
    int currentPlayerCount;
    std::vector<PlayerInfo> players;
};
