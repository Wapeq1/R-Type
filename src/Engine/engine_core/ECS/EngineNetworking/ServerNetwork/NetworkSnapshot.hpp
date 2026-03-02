#pragma once

#include <string>
#include <cstdint>

namespace ecs {

using NetworkEntityID = uint32_t;
using SnapshotSeq     = uint32_t;
using PlayerID = uint32_t;

// Message types
enum NetworkMessageType : uint8_t {
    MSG_INPUT_STATE     =   0x10,
    MSG_SNAPSHOT        =   0x20,
    MSG_SNAPSHOT_ACK    =   0x21,
};

// Component mask bits
enum SnapshotComponentBits : uint32_t {
    SNAP_TRANSFORM = 1 << 0,
    SNAP_MOTION    = 1 << 1,
    SNAP_PLAYER    = 1 << 2,
    SNAP_RENDER    = 1 << 3,
    SNAP_HEALTH    = 1 << 4,
};

// Network-safe component views
struct NetTransform {
    float x;
    float y;
    float rotation;
    float scale;
};

struct NetMotion {
    float vx;
    float vy;
};

struct NetPlayer {
    std::string pseudo;
    uint32_t owner;
    uint32_t score;
};

} // namespace ecs
