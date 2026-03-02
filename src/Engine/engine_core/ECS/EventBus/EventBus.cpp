#include "EventBus.hpp"

namespace ecs {

void EventBus::dispatch(World& world) {
    for (auto& [type, storage] : _events) {
        storage->dispatch_listeners(world);
    }
}

}
