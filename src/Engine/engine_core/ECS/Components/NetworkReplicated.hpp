// #pragma once

// struct NetworkReplicated {
// 	// used to make a map client side with [entity, net_id] to easily mod that entity later
//     uint32_t net_id;

//     uint32_t mask;       // which components to sync?
//     // potentially make it modular so users can add their component but for now will be 
//     // hard coded component
    
//     bool owned_by_client;
// };

#pragma once

#include <cstdint>
#include "../EngineNetworking/ServerNetwork/NetworkSnapshot.hpp"

struct NetworkReplicated {
    ecs::NetworkEntityID netId;
    uint32_t owner; // PlayerID or 0xFFFFFFFF for server-owned
};
