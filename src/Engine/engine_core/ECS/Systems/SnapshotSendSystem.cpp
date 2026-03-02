#include "./SnapshotSendSystem.hpp"

namespace ecs {

void SnapshotSendSystem(World& w, const float /*dt*/) {
    auto& registry = w.registry;
    auto& netCtx   = w.ctx().get<ServerNetworkContext>();

    // if goes over max of SnapshotSeq go back to 0
    w.upSnapshotSeq();

    std::vector<uint8_t> basePayload;
    basePayload.reserve(4096);

    // Header
    basePayload.push_back(MSG_SNAPSHOT);
    net::write(basePayload, w.gSnapshotSeq());

    uint16_t entityCount = 0;
    size_t entityCountOffset = basePayload.size();
    net::write(basePayload, entityCount); // placeholder

    auto& netReps = registry.get_components<NetworkReplicated>();
    auto& trans   = registry.get_components<Transform>();
    auto& motion  = registry.get_components<Motion>();
    auto& render  = registry.get_components<NetRendererID>();
    registry.register_component<Health>();
    auto& healths  = registry.get_components<Health>();
    auto& players = registry.get_components<PlayerStat>();

    for (size_t i = 0; i < netReps.size(); ++i) {
        if (!netReps[i])
            continue;

        uint32_t mask = 0;
        if (trans[i])  mask |= SNAP_TRANSFORM;
        if (motion[i]) mask |= SNAP_MOTION;
        if (players[i]) mask |= SNAP_PLAYER;
        if (render[i]) mask |= SNAP_RENDER;

        if (mask == 0)
            continue;

        net::write(basePayload, netReps[i]->netId);
        net::write(basePayload, mask);

        if (mask & SNAP_TRANSFORM) {
            NetTransform nt {
                trans[i]->x,
                trans[i]->y,
                trans[i]->rotation,
                trans[i]->scale
            };
            net::write(basePayload, nt);
        }

        if (mask & SNAP_MOTION) {
            NetMotion nm {
                motion[i]->velocityX,
                motion[i]->velocityY
            };
            net::write(basePayload, nm);
        }

        if (mask & SNAP_PLAYER) {
            net::writeString(basePayload, players[i]->pseudo);
            net::write(basePayload, players[i]->ownedBy);
            net::write(basePayload, players[i]->score);
            net::write(basePayload, players[i]->alive);
            net::write(basePayload, players[i]->laserOn);
        }

        if (mask & SNAP_RENDER) {
            net::write(basePayload, render[i]->id);

            net::write(basePayload, healths[i]->invincible);
            net::write(basePayload, healths[i]->hit);
        }

        entityCount++;
    }

    // Patch entity count
    std::memcpy(basePayload.data() + entityCountOffset, &entityCount, sizeof(entityCount));

    for (auto& p : netCtx.players) {
        PlayerID playerID = *w.networkInbox().getPlayerIDFromEndpoint(p.udpEndpoint);
        Message msg;
        msg.payload = basePayload; // COPY

        // later move this at begining but needs to be read at begining too
        net::writeString(msg.payload, p.pseudo);
        net::write(msg.payload, playerID);

        msg.length  = static_cast<uint128_t>(msg.payload.size());
        msg.crc     = 0;
        netCtx.server->sendUDP(msg, p.udpEndpoint);
    }
}

// void SnapshotAckReceiver(World &w, const float /*dt*/) {
//     auto& inbox = w.networkInbox();
//
//     while (auto opt = inbox.queues[MSG_SNAPSHOT_ACK].pop()) {
//         auto& msg = *opt;

//         size_t offset = 0;

//         uint32_t seq;
//         if (!net::read(msg.data, offset, seq))
//             continue;

//     }
// }

} // namespace ecs
