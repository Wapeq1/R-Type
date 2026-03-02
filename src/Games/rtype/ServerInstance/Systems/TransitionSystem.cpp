/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** TransitionSystem
*/

#include "TransitionSystem.hpp"
#include "SendGameStateSystem.hpp"

void TransitionSystem(ecs::World &w, const float dt)
{
	auto &gs = w.ctx().get<rtype::GameState>();

	if (gs.inMenutoGame) {
		gs.menuToGameTimer += dt;
		if (gs.menuToGameTimer > gs.menuToGameDuration) {
			SendStateSystem(w);
			gs.inGame = true;
			gs.inMenutoGame = false;
			gs.menuToGameTimer = 0.f;
		}
	}
	if (gs.inLevelTransition) {
		gs.menuToGameTimer += dt;
		if (gs.menuToGameTimer > gs.menuToGameDuration) {
			SendStateSystem(w);
			gs.inGame = true;
			gs.inLevelTransition = false;
			gs.menuToGameTimer = 0.f;
		}
	}
	if (gs.inEndTransition) {
		gs.menuToGameTimer += dt;
		if (gs.menuToGameTimer > gs.menuToGameDuration) {
			SendStateSystem(w);
			gs.inEnd = true;
			gs.menuToGameTimer = 0.f;
		}
	}
}
