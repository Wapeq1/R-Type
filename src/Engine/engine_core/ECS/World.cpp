#include "World.hpp"

namespace ecs {
	void World::update(const float dt) {
	    for (auto &sys : _systems) {
	        sys(*this, dt);
	    }
        // registry.run_systems(*this, dt);
        _evtBus.dispatch(*this);

        _npt.beginFrame();
    }

    Resources &World::ctx(void) {
        return _ctx;
    }

    InputManager &World::npt(void) {
        return _npt;
    }

    SFMLGraphicsEngine &World::gfx(void) {
        return *_gfx;
    }

    NetworkEntityID World::newNetID(void) {
        return _lastNetID++;
    }

    NetworkInbox &World::networkInbox() {
        return _ntwInbox;
    }

    EventBus &World::evtBus(void) {
        return _evtBus;
    }

    WorldConfig World::config(void) {
        return _config;
    }

    bool World::isWorldGraphic(void) {
    	return _graphicDisplay;
    }

    void World::upSnapshotSeq(void) {
        ++snapshotSeq;
    }

    SnapshotSeq World::gSnapshotSeq(void) {
        return snapshotSeq;
    }

    void World::stopGame(void) {
        _gameRunning = false;
    }
}