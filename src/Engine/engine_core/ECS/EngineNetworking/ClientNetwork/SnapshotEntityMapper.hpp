#pragma once

#include "../ServerNetwork/NetworkSnapshot.hpp"
#include "../../World.hpp"

#include <unordered_map>
#include <unordered_set>

namespace ecs {

class SnapshotEntityMapper {
public:
    std::optional<ecs::entity> getIfExists(NetworkEntityID id) const {
        auto it = _map.find(id);
        if (it == _map.end())
            return std::nullopt;

        return _em.entityForIndex(it->second);
    }

    ecs::entity getOrCreate(ecs::World& w, NetworkEntityID id) {
        auto it = _map.find(id);
        if (it != _map.end())
            return _em.entityForIndex(it->second);

        ecs::entity e = w.registry.spawn_entity();
        _map.emplace(id, e.id());
        return e;
    }

    void erase(NetworkEntityID id) {
        _map.erase(id);
    }

    std::unordered_set<NetworkEntityID> aliveEntities;

private:
    std::unordered_map<NetworkEntityID, std::size_t> _map;

    EntityManager _em;
};

} // namespace ecs
