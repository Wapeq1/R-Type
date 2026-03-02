#include "./SnapshotReceiveSystem.hpp"

namespace ecs {

void SnapshotReceiveSystem(World& w, const float /*dt*/, ecs::sparse_array<Texture>& texs) {
    auto& inbox = w.networkInbox();
    auto& netCtx = w.ctx().get<ClientNetworkContext>();

    w.registry.register_component<Health>();

    static SnapshotEntityMapper mapper;
    static SnapshotSeq lastProcessedSnapshot;

    while (auto opt = inbox.queues[MSG_SNAPSHOT].pop()) {
        auto& msg = *opt;

        size_t offset = 0;
        SnapshotSeq seq;
        if (!net::read(msg.data, offset, seq))
            continue;

        uint16_t entityCount;
        if (!net::read(msg.data, offset, entityCount))
            continue;

        std::unordered_set<NetworkEntityID> newAliveEntities;

        for (uint16_t i = 0; i < entityCount; ++i) {
            NetworkEntityID netId;
            uint32_t mask;

            if (!net::read(msg.data, offset, netId)) break;
            if (!net::read(msg.data, offset, mask)) break;

            entity e = mapper.getOrCreate(w, netId);

            newAliveEntities.insert(netId);

            if (mask & SNAP_TRANSFORM) {
                NetTransform nt;
                net::read(msg.data, offset, nt);
                w.registry.emplace_component<Transform>(e, nt.x, nt.y, nt.rotation, nt.scale);
            }

            if (mask & SNAP_MOTION) {
                NetMotion nm;
                net::read(msg.data, offset, nm);
                auto& m = w.registry.emplace_component<Motion>(e);
                m->velocityX = nm.vx;
                m->velocityY = nm.vy;
            }

            if (mask & SNAP_PLAYER) {
                std::string pseudo;
                uint32_t owner;
                uint32_t score = 0;
                bool alive = true;
                bool laserOn = true;

                net::readString(msg.data, offset, pseudo);
                net::read(msg.data, offset, owner);
                net::read(msg.data, offset, score);
                net::read(msg.data, offset, alive);
                net::read(msg.data, offset, laserOn);

                auto &ps = w.registry.add_component<PlayerStat>(e, PlayerStat{pseudo, owner, score, alive});
                ps->laserOn = laserOn;
            }

            if (mask & SNAP_RENDER) {
                VisualAssetID rid;
                net::read(msg.data, offset, rid);

                bool invincible = false;
                bool hit = false;
                net::read(msg.data, offset, invincible);
                net::read(msg.data, offset, hit);
                auto& h = w.registry.add_component<Health>(e, Health{invincible});
                h->hit = hit;

                auto& opt = texs[e];
                if (opt && opt->texture_id == static_cast<uint16_t>(rid))
                    continue;
                w.registry.emplace_component<Renderable>(e, true);
                auto& txtu = w.registry.emplace_component<Texture>(e, static_cast<uint16_t>(rid), AssetIDtoPath.at(rid).path);
                txtu->loaded = false;
                txtu->rect = AssetIDtoPath.at(rid).rect;

            }
        }

        for (auto netid : mapper.aliveEntities) {
            if (!newAliveEntities.contains(netid)) {
                if (auto entOpt = mapper.getIfExists(netid)) {
                    w.registry.kill_entity(*entOpt);
                    mapper.erase(netid);
                }
            }
        }

        mapper.aliveEntities = newAliveEntities;

        // later need to be moved at beginig cause more sens
        auto& cltInfo = w.ctx().get<ClientOwnInfo>();

        std::string pseudo;
        net::readString(msg.data, offset, pseudo);

        uint32_t id;
        net::read(msg.data, offset, id);

        cltInfo.pseudo = pseudo;
        cltInfo.ID = id;

        // Send ACK
        Message ack;
        ack.payload.push_back(MSG_SNAPSHOT_ACK);
        net::write(ack.payload, seq);
        ack.length = static_cast<uint128_t>(ack.payload.size());
        ack.crc = 0;

        netCtx.ntwClient->sendUDP(ack, netCtx.serverEndpoint);
        lastProcessedSnapshot = seq;
    }
}

} // namespace ecs
