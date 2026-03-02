#include "Ecs.hpp"	

namespace ecs {

	void Engine::addGraphicsTools(World &w) {
        w.register_component<Transform>();
        w.register_component<Renderable>();
        w.register_component<Texture>();
        w.register_component<Text>();
        w.register_component<Camera>();
    }

    // params of this function will just be the config struct holding all infos
    World &Engine::create_world(bool graphicDisplay, unsigned int screenX, unsigned int screenY) {
        worlds.emplace_back(std::make_unique<World>(graphicDisplay, screenX, screenY));
        World &w = *worlds.back();
        w.ctx().emplace<InputManager>();

        if (graphicDisplay) {
            w.register_component<Camera>();
            w.add_system<Camera>(CameraUpdateSystem);
        }
        return w;
    }

    void Engine::run(World &world) {
        if (world.isWorldGraphic()) {
            addGraphicsTools(world); 
        }
        world.run();
    }

}
