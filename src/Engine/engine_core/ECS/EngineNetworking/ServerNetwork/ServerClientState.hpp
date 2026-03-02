#pragma once

#include <cstdint>
#include <chrono>

namespace ecs {

struct ServerClientState {
    uint32_t lastAckedSnapshot = 0;
    std::chrono::steady_clock::time_point lastHeard;
    bool connected = true;
};

} // namespace ecs
