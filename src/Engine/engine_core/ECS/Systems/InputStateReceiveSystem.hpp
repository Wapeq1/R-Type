#pragma once

#include "../World.hpp"
#include "../InputsHandler/InputManager.hpp"
#include "../EngineNetworking/ServerNetwork/SnapshotSerialization.hpp"

namespace ecs {

void InputStateReceiveSystem(World& w, const float /*dt*/);

} // namespace ecs
