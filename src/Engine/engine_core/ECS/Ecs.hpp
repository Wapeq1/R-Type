#pragma once
#include "World.hpp"
#include <memory>
#include <vector>
// #include "InputsHandler/InputManager.hpp"

#include "Systems/CameraUpdateSystem.hpp"
#include "Components/Transform.hpp"
#include "Components/Renderable.hpp"
#include "Components/Texture.hpp"
#include "Components/Text.hpp"

#include <iostream>

#if !defined(ECS_COMPAT_INIT)
#if defined(_WIN32)
// MSVC does not support C99 compound literals like (Type){...}.
#define ECS_COMPAT_INIT(T, ...) T{__VA_ARGS__}
#define ECS_COMPAT_INIT_EMPTY(T) T{}
#else
#define ECS_COMPAT_INIT(T, ...) (T){__VA_ARGS__}
#define ECS_COMPAT_INIT_EMPTY(T) (T){}
#endif
#endif
// LOGIC BEHIND IT ALL

// The idea with worlds is for the end to have savable world just like exe almost that i can start at anytime
// so when a player creates its lobby a thread is started and the world launch
// for now when a world is created the world is only populated by native components & systems
// and its the code of the game who is responsible to add all components & entity & systems of its choice
// after its creations before calling the run function
// But the goal would be to automate this in a separate code so i can just call
// a start world function with a namefile in param that will then parse the file and create
// all the entity and systems and component the game maker wants to lighten up the game code

// -----------------------------
// Example engine components
// -----------------------------

// URGENT
// URGENT
// URGENT
// add the network component and think of the logic on how it works internaly
// think if the component serialize and deserialize itself so network doesnt have to know how to?
// URGENT
// URGENT
// URGENT

namespace ecs {

class Engine {
public:
    Engine() = default;

    void addGraphicsTools(World &w);

    // params of this function will just be the config struct holding all infos
    World &create_world(bool graphicDisplay = true, unsigned int screenX = 1920, unsigned int screenY = 1080);

    void run(World &world);

private:
    std::vector<std::unique_ptr<World>> worlds;

    // --- Engine-native systems ---
};

}
