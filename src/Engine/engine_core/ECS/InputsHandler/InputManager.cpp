#include "InputManager.hpp"

namespace ecs {

const KeyState& InputManager::getKey(PlayerID pid, KeyCode key) const {
    static KeyState emptyState{};
    auto playerIt = inputs.find(pid);
    if(playerIt == inputs.end())
        return emptyState;

    auto keyIt = playerIt->second.find(key);
    if(keyIt == playerIt->second.end())
        return emptyState;

    return keyIt->second;
}

bool InputManager::isHeld(PlayerID pid, KeyCode key) const {
    return getKey(pid, key).held;
}

bool InputManager::wasPressed(PlayerID pid, KeyCode key) const {
    return getKey(pid, key).pressed;
}

bool InputManager::wasReleased(PlayerID pid, KeyCode key) const {
    return getKey(pid, key).released;
}

// Feed from local system input or network replicated commands
void InputManager::feedKeyEvent(PlayerID pid, KeyCode key, bool down) {
    KeyState &ks = inputs[pid][key];

    if(ks.held != down) {
        ks.held = down;

        if(down) ks.pressed  = true;
        else     ks.released = true;

        changedKeys.emplace_back(pid, key);
    }
}

// Call once at start of every ECS tick/frame
void InputManager::beginFrame(void) {
    // Reset only the keys that changed last frame
    for(auto &entry : changedKeys) {
        auto &[pid, key] = entry;
        KeyState &ks = inputs[pid][key];
        ks.pressed = false;
        ks.released = false;
    }
    changedKeys.clear();
}

}