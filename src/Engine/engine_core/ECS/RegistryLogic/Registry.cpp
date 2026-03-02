#include "Registry.hpp"

namespace ecs {

entity Registry::spawn_entity(void) {
    return _em.create();
}

entity Registry::entity_from_index(size_t i) const {
    return _em.entityForIndex(i);
}

void Registry::kill_entity(entity const &e) {
    for (auto &fn : _erase)
        fn(*this, e);
    _em.destroy(e);
}

// void Registry::run_systems(World &w, const float dt) {
//     for (auto &sys : _systems) {
//         sys(w, dt);
//     }
// }

}
