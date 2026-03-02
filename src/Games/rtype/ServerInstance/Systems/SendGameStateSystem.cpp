/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** SendGameStateSystem
*/

#include "SendGameStateSystem.hpp"

void SendStateSystem(ecs::World& w) {
    auto &netCtx = w.ctx().get<ServerNetworkContext>();
    auto &gs = w.ctx().get<rtype::GameState>();

    Message msg;
    msg.payload.reserve(10);
    msg.payload.push_back(rtype::MSG_GAME_STATE);

    net::write(msg.payload, gs.inMenu);
    net::write(msg.payload, gs.inMenutoGame);
    net::write(msg.payload, gs.inGame);
    net::write(msg.payload, gs.inLevelTransition);
    net::write(msg.payload, gs.inEnd);

    msg.length = static_cast<uint128_t>(msg.payload.size());
    msg.crc = 0;

    for (auto& p : netCtx.players) {
        netCtx.server->sendUDP(msg, p.udpEndpoint);
    }
}

void SendPlayerWeaponSystem(ecs::World& w) {
    auto &netCtx = w.ctx().get<ServerNetworkContext>();
    auto &gs = w.ctx().get<rtype::GameState>();

    if (gs.inGame) {
        return;
    }

    Message msg;
    msg.payload.reserve(10);
    msg.payload.push_back(rtype::MSG_GAME_STATE);

    net::write(msg.payload, gs.inMenu);

    msg.length = static_cast<uint128_t>(msg.payload.size());
    msg.crc = 0;

    for (auto& p : netCtx.players) {
        netCtx.server->sendUDP(msg, p.udpEndpoint);
    }
}


void GameStateSendSystem(ecs::World& w, const float dt) {
    auto &gs = w.ctx().get<rtype::GameState>();

    gs.sendStateTimer += dt;

    if (gs.sendStateTimer < gs.sendStateDelay)
        return;

    SendStateSystem(w);
    gs.sendStateTimer = 0.f;
}
