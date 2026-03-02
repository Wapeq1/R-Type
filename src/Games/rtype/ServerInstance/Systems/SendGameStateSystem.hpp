/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** SendGameStateSystem
*/

#include "../../../../Engine/engine_core/ECS/World.hpp"
#include "../../shared/VisualAssetID.hpp"
#include "../../../../Engine/engine_core/ECS/EngineNetworking/ServerNetwork/SnapshotSerialization.hpp"

void SendStateSystem(ecs::World& w);

void GameStateSendSystem(ecs::World& w, const float dt);
