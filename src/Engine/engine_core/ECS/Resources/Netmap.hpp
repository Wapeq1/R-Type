#pragma once

#include <cstdint>
#include <unordered_map>

struct Netmap {
    std::unordered_map<uint32_t, ecs::entity>* netIdMap = nullptr;
}