#include "./InputStateReceiveSystem.hpp"

namespace ecs {

void InputStateReceiveSystem(World& w, const float /*dt*/) {
    auto& inbox = w.networkInbox();
    auto& input = w.npt();

    while (auto opt = inbox.queues[MSG_INPUT_STATE].pop()) {
        auto& msg = *opt;

        size_t offset = 0;

        uint32_t seq;
        uint32_t mask;

        if (!net::read(msg.data, offset, seq)) continue;
        if (!net::read(msg.data, offset, mask)) continue;

        PlayerID pid = msg.playerId;

        for (uint16_t k = 0; k < static_cast<uint16_t>(KeyCode::Key_Z) + 1; ++k) {
            bool held = (mask & (1u << k)) != 0;
            input.feedKeyEvent(pid, static_cast<KeyCode>(k), held);
        }
    }
}

} // namespace ecs
