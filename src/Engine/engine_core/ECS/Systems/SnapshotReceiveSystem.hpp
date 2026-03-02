#pragma once

#include "../EngineNetworking/ServerNetwork/NetworkSnapshot.hpp"
#include "../EngineNetworking/ServerNetwork/SnapshotSerialization.hpp"
#include "../EngineNetworking/ClientNetwork/SnapshotEntityMapper.hpp"

#include "../Components/Motion.hpp"
#include "../Components/PlayerStat.hpp"
#include "../Components/Texture.hpp"
#include "../../../../Games/rtype/ServerInstance/Components/Health.hpp"

#include "../../../../Games/rtype/shared/VisualAssetID.hpp"

#include "../World.hpp"

namespace ecs {

void SnapshotReceiveSystem(World& w, const float /*dt*/, ecs::sparse_array<Texture>& texs);

} // namespace ecs
