#pragma once

#include "../EngineNetworking/ServerNetwork/NetworkSnapshot.hpp"
#include "../EngineNetworking/ServerNetwork/SnapshotSerialization.hpp"
#include "../EngineNetworking/ServerNetwork/ServerClientState.hpp"

#include "../Components/NetworkReplicated.hpp"
#include "../Components/Transform.hpp"
#include "../Components/Renderable.hpp"
#include "../Components/Motion.hpp"
#include "../Components/PlayerStat.hpp"
#include "../Components/NetRendererID.hpp"
#include "../../../../Games/rtype/ServerInstance/Components/Health.hpp"

#include "../World.hpp"

namespace ecs {

void SnapshotSendSystem(World& w, const float /*dt*/);

// void SnapshotAckReceiver(World &w, const float /*dt*/);

} // namespace ecs
