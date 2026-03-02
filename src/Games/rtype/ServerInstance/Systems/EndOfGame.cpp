/*
** EPITECH PROJECT, 2026
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** EndOfGame
*/

#include "EndOfGame.hpp"

void QuitGameSystem(ecs::World &w, const float dt, ecs::sparse_array<PlayerStat>& plys)
{
	auto &gs = w.ctx().get<rtype::GameState>();

	unsigned int playerDisconnected = 0;

	for (size_t i = 0; i < plys.size(); ++i) {
        if (!plys[i])
        	continue;

        if (plys[i]->sinceLastHeartbeat >= gs.timeBeforeDisconnect) {
        	++playerDisconnected;
        }
    }

    if (playerDisconnected >= gs.playerCount) {
    	std::cout << "STOPPING GAME NO MORE PLAYERS CONNECTED\n";
    	w.stopGame();
    }
}

void EndGameSystem(ecs::World &w, const float dt, ecs::sparse_array<PlayerStat>& plys)
{
	auto &gs = w.ctx().get<rtype::GameState>();

	if (gs.inGame && w.ctx().get<BossSpawnState>().level >= 3) {
		gs.inEndTransition = true;
		gs.inGame = false;
		return;
	}
	if (gs.inEnd) {
		auto &transforms = w.registry.get_components<Transform>();
		w.ctx().get<rtype::GameState>().playerCount = 0;

		std::vector<size_t> players;
		players.reserve(plys.size());

		for (size_t i = 0; i < plys.size(); ++i) {
			if (plys[i] && transforms[i]) {
				players.push_back(i);
			}
		}

		const float centerX = 0.0f;
		const float centerY = 0.0f;
		const float spacing = 400.0f;

		const size_t count = players.size();
		if (count > 0) {
			const float startX = centerX - spacing * (static_cast<float>(count - 1) * 0.5f);
			for (size_t idx = 0; idx < count; ++idx) {
				auto& t = *transforms[players[idx]];
				t.x = startX + spacing * static_cast<float>(idx);
				t.y = centerY;
			}
		}
	}
}