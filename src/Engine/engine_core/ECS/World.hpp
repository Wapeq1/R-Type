#pragma once
#include "./RegistryLogic/Registry.hpp"
#include "./Resources/Resources.hpp"
#include "./EventBus/EventBus.hpp"
#include "./EngineNetworking/NetworkMailbox.hpp"
#include "./graphics/GraphicsEngine.hpp"
#include "./InputsHandler/InputManager.hpp"
#include <chrono>
#include "./EngineNetworking/ServerNetwork/NetworkSnapshot.hpp"
#if defined(_WIN32)
#include <windows.h>
#endif
// -----------------------------
// World: holds a registry and higher-level utilities
// -----------------------------

// using clock_t = std::chrono::high_resolution_clock;
// using time_point = std::chrono::time_point<std::chrono::high_resolution_clock>;


// world config will later be a json file to parse so user can modify it without
// having to access the ECS code.
struct WorldConfig {
    float _airResistance = 2.0f;
    float _gravity = 0.0f;
};

static constexpr float FIXED_DT = 1.0f / 60.0f; // 50 ticks/sec

#include "../../../Tools/Network/ClientNetworkService/ClientNetworkService.hpp"
#include "../../../Tools/Network/ServerNetworkService/ServerNetworkService.hpp"
#include <asio.hpp>

// client needed struct (added in the ressources when starting game)
struct ClientNetworkContext {
    NetworkClient* ntwClient = nullptr;  // Pointer to the Room's _gameServer
    asio::ip::udp::endpoint serverEndpoint;  // Where to send UDP messages
    bool isServer = false;  // true if this is the server simulation
};


// server needed structs (added in the ressources when starting game)

struct ServerNetworkContext {
    NetworkServer* server = nullptr;  // Pointer to the Room's _gameServer
    bool isServer = true;  // true if this is the server simulation

    std::vector<PlayerPseudoAndEndpoint> players;  // Where to send UDP messages
};

namespace ecs {

class World {
public:

    World(bool graphicDisplay = false, unsigned int screenX = 1920, unsigned int screenY = 1080): _graphicDisplay(graphicDisplay) {
        if (_graphicDisplay) {
            _gfx = std::make_unique<SFMLGraphicsEngine>(screenX, screenY);
        }
        _lastNetID = 0;
    }

    // void addGraphicsTools(void);

    // World = simulation state + resources

    //public may change to private ?? see later 
    //Registry = static ECS data
    Registry registry;

    // may delet since you can just call from registry because its public for now
    // template<typename... Components, typename Func>
    // void add_system(Func&& f) {
    //     registry.add_system<Components...>(std::forward<Func>(f));
    // }

    template<typename Component>
    sparse_array<Component>& register_component(void) {
        return registry.register_component<Component>();
    }

    void feedInput(sf::Keyboard::Key sfKey, bool down)
    {
        // InputManager& _npt = world.ctx().get<InputManager>();

        ecs::KeyCode key;
        switch (sfKey) {
            case sf::Keyboard::Key::Up:    key = ecs::KeyCode::Key_Up; break;
            case sf::Keyboard::Key::Down:  key = ecs::KeyCode::Key_Down; break;
            case sf::Keyboard::Key::Left:  key = ecs::KeyCode::Key_Left; break;
            case sf::Keyboard::Key::Right: key = ecs::KeyCode::Key_Right; break;
            case sf::Keyboard::Key::Space: key = ecs::KeyCode::Key_Space; break;
            case sf::Keyboard::Key::A:     key = ecs::KeyCode::Key_A; break;
            case sf::Keyboard::Key::B:     key = ecs::KeyCode::Key_B; break;
            case sf::Keyboard::Key::C:     key = ecs::KeyCode::Key_C; break;
            case sf::Keyboard::Key::D:     key = ecs::KeyCode::Key_D; break;
            case sf::Keyboard::Key::E:     key = ecs::KeyCode::Key_E; break;
            case sf::Keyboard::Key::F:     key = ecs::KeyCode::Key_F; break;
            case sf::Keyboard::Key::G:     key = ecs::KeyCode::Key_G; break;
            case sf::Keyboard::Key::H:     key = ecs::KeyCode::Key_H; break;
            case sf::Keyboard::Key::I:     key = ecs::KeyCode::Key_I; break;
            case sf::Keyboard::Key::J:     key = ecs::KeyCode::Key_J; break;
            case sf::Keyboard::Key::K:     key = ecs::KeyCode::Key_K; break;
            case sf::Keyboard::Key::L:     key = ecs::KeyCode::Key_L; break;
            case sf::Keyboard::Key::M:     key = ecs::KeyCode::Key_M; break;
            case sf::Keyboard::Key::N:     key = ecs::KeyCode::Key_N; break;
            case sf::Keyboard::Key::O:     key = ecs::KeyCode::Key_O; break;
            case sf::Keyboard::Key::P:     key = ecs::KeyCode::Key_P; break;
            case sf::Keyboard::Key::Q:     key = ecs::KeyCode::Key_Q; break;
            case sf::Keyboard::Key::R:     key = ecs::KeyCode::Key_R; break;
            case sf::Keyboard::Key::S:     key = ecs::KeyCode::Key_S; break;
            case sf::Keyboard::Key::T:     key = ecs::KeyCode::Key_T; break;
            case sf::Keyboard::Key::U:     key = ecs::KeyCode::Key_U; break;
            case sf::Keyboard::Key::V:     key = ecs::KeyCode::Key_V; break;
            case sf::Keyboard::Key::W:     key = ecs::KeyCode::Key_W; break;
            case sf::Keyboard::Key::X:     key = ecs::KeyCode::Key_X; break;
            case sf::Keyboard::Key::Y:     key = ecs::KeyCode::Key_Y; break;
            case sf::Keyboard::Key::Z:     key = ecs::KeyCode::Key_Z; break;
            default: return;
        }

        PlayerID pid = 1; // Local player
        _npt.feedKeyEvent(pid, key, down);
    }

    void run_world_graphic(void) {
        // SFMLGraphicsEngine &gfx = _ctx().get<SFMLGraphicsEngine>();
        auto &window = _gfx->window();

        // auto previous = std::chrono::high_resolution_clock::now();
        
        using clock = std::chrono::high_resolution_clock;

        float accumulator = 0.0f;
        auto previous = clock::now();


        while (window.isOpen())
        {
#if defined(_WIN32)
            // Qt can leave a WM_QUIT in the queue after its event loop exits; drop it so SFML doesn't close.
            MSG msg;
            while (PeekMessage(&msg, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE)) {
            }
#endif
            // auto now = std::chrono::high_resolution_clock::now();
            // _deltaTime = std::chrono::duration<float>(now - previous).count();
            // previous = now;
            auto now = clock::now();
            float frameTime = std::chrono::duration<float>(now - previous).count();
            previous = now;

            accumulator += frameTime;

            // Process events
            while (const std::optional event = window.pollEvent())
            {
                // Close window: exit
                if (event->is<sf::Event::Closed>())
                    window.close();

                if (auto* key = event->getIf<sf::Event::KeyPressed>()) {
                    feedInput(key->code, true);
                }
                if (auto* key = event->getIf<sf::Event::KeyReleased>()) {
                    feedInput(key->code, false);
                }
                // gfx.eventCheck();
            }

            while (accumulator >= FIXED_DT) {
                update(FIXED_DT);   // ECS tick
                accumulator -= FIXED_DT;
            }
            // update(_deltaTime);
            _gfx->clear();
            _gfx->renderAllDrawables(*this, frameTime);
            _gfx->display();
        }
    }

    void run_world(void) {
        using clock = std::chrono::high_resolution_clock;

        auto previous = clock::now();
        float accumulator = 0.0f;

        _gameRunning = true;

        while (_gameRunning) {
            auto now = clock::now();
            float frameTime = std::chrono::duration<float>(now - previous).count();
            previous = now;

            // Avoid spiral of death
            if (frameTime > 0.25f)
                frameTime = 0.25f;

            accumulator += frameTime;

            while (accumulator >= FIXED_DT) {
                update(FIXED_DT);   // ECS tick
                accumulator -= FIXED_DT;
            }

            // Optional: sleep a bit to avoid 100% CPU
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }

    void run(void) {

        // update delta time
        if (_graphicDisplay) {
            // addGraphicsTools();
            run_world_graphic();
        } else {
            run_world();
        }
    }

    void update(float dt);

    Resources &ctx(void);

    InputManager &npt(void);
    
    SFMLGraphicsEngine &gfx(void);

    NetworkEntityID newNetID(void);

    NetworkInbox& networkInbox(void);

    EventBus &evtBus(void);

    WorldConfig config(void);

    bool isWorldGraphic(void);

    void upSnapshotSeq(void);

    SnapshotSeq gSnapshotSeq(void);

    template<class... Components, typename Function>
    void add_system(Function &&f) {
        _systems.emplace_back(
            [func = std::forward<Function>(f)](World &w, const float dt) {
                func(
                    w, dt,
                    w.registry.get_components<Components>()...
                );
            }
        );
    }

    void stopGame(void);

    // void run_systems(World &w, const float dt);

private:
    bool _gameRunning;

    bool _graphicDisplay;
    float _deltaTime = 0.0f;

    SnapshotSeq snapshotSeq = 0;

    WorldConfig _config;

    std::vector<std::function<void(World&, const float)>> _systems;

    InputManager _npt;

    std::unique_ptr<SFMLGraphicsEngine> _gfx;

    NetworkEntityID _lastNetID;

    // stores all messages received
    NetworkInbox _ntwInbox;

    // Resources = place to store resources needed in systems
    // since systems only take the world as a param
    Resources _ctx;
    
    // EventBus = store callbacks for specific event
    // multiple callback per event possible
    EventBus _evtBus;
};

}
