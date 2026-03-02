#include "./InputStateSendSystem.hpp"

namespace ecs {

void InputStateSendSystem(World& w, const float /*dt*/) {
    auto& netCtx = w.ctx().get<ClientNetworkContext>();
    if (netCtx.isServer || !netCtx.ntwClient)
        return;

    auto& input = w.npt();

    w.upSnapshotSeq();

    uint32_t seq = w.gSnapshotSeq();

    constexpr PlayerID localPid = 1;

    uint32_t mask = 0;
    for (uint16_t k = 0; k < static_cast<uint16_t>(KeyCode::Key_Z) + 1; ++k) {
        if (input.isHeld(localPid, static_cast<KeyCode>(k))) {
            mask |= (1u << k);
        }
    }

    Message msg;
    msg.payload.reserve(9);
    msg.payload.push_back(MSG_INPUT_STATE);

    msg.payload.insert(msg.payload.end(),
        reinterpret_cast<uint8_t*>(&seq),
        reinterpret_cast<uint8_t*>(&seq) + sizeof(seq));

    msg.payload.insert(msg.payload.end(),
        reinterpret_cast<uint8_t*>(&mask),
        reinterpret_cast<uint8_t*>(&mask) + sizeof(mask));

    msg.length = static_cast<uint128_t>(msg.payload.size());
    msg.crc = 0;

    netCtx.ntwClient->sendUDP(msg, netCtx.serverEndpoint);
}

} // namespace ecs
