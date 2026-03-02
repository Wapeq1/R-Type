#include "Entity.hpp"

namespace ecs {

// class entity Methods
entity::operator std::size_t(void) const noexcept {
	return _id;
}

std::size_t entity::id(void) const noexcept {
	return _id;
}

bool entity::valid(void) const noexcept {
	return _id != static_cast<std::size_t>(-1);
}


// class EntityManager Methods
entity EntityManager::create(void) {
    if (!_free.empty()) {
        entity e(_free.back());
        _free.pop_back();
        return e;
    }
    return entity(_next++);
}

void EntityManager::destroy(entity e) {
    _free.push_back(e);
}

size_t EntityManager::alive_count(void) const {
	return _next - _free.size();
}

entity EntityManager::entityForIndex(size_t id) const {
	return entity(id);
}

}
