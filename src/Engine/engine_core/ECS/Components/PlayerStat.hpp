#pragma once

#include <cstdint>
#include <string>
#include <utility>

struct PlayerStat {
    std::string pseudo;
    uint32_t ownedBy;
    uint32_t score = 0;
    bool alive = true;
    bool playerReady = false;

    float sinceLastHeartbeat = 0.f;

    bool laserOn = false;
};
