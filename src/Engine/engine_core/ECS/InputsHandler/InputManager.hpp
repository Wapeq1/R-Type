#pragma once

// this code and inputs will be accessed by both network
// (registering input when receiving client message) and
// in game systems so has to be atomic values with blockers
// since the network will run in a separate thread

// later needs to be linked or at least called by the network
// to register user inputs. (captured by sfml ?)

#include <unordered_map>
#include <vector>
#include <cstdint>
#include <utility>

namespace ecs {

struct KeyState {
    bool held = false;      // Continuous state: true while key is down
    bool pressed = false;   // Single-frame: true only when just pressed
    bool released = false;  // Single-frame: true only when just released
};

// You can extend this to match your engine/platform.
enum class KeyCode : uint16_t {
    Key_Up,
    Key_Down,
    Key_Left,
    Key_Right,
    Key_Space,
    Key_Escape,
    Key_A,
    Key_B,
    Key_C,
    Key_D,
    Key_E,
    Key_F,
    Key_G,
    Key_H,
    Key_I,
    Key_J,
    Key_K,
    Key_L,
    Key_M,
    Key_N,
    Key_O,
    Key_P,
    Key_Q,
    Key_R,
    Key_S,
    Key_T,
    Key_U,
    Key_V,
    Key_W,
    Key_X,
    Key_Y,
    Key_Z
    // Add more keys here...
};

using PlayerID = uint32_t;

class InputManager {
public:
    // InputState is private to manager, but systems access via getInput() API
    const KeyState& getKey(PlayerID pid, KeyCode key) const;

    bool isHeld(PlayerID pid, KeyCode key) const;

    bool wasPressed(PlayerID pid, KeyCode key) const;

    bool wasReleased(PlayerID pid, KeyCode key) const;

    // Feed from local system input or network replicated commands
    void feedKeyEvent(PlayerID pid, KeyCode key, bool down);

    // Call once at start of every ECS tick/frame
    void beginFrame(void);
private:
    std::unordered_map<PlayerID, std::unordered_map<KeyCode, KeyState>> inputs;

    // For resetting only updated keys
    std::vector<std::pair<PlayerID, KeyCode>> changedKeys;
};

}
