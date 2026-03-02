#pragma once

#include "Entity.hpp"
#include "SparseArray.hpp"

#include <unordered_map>
#include <typeindex>
#include <any>
#include <functional>
#include <stdexcept>

namespace ecs {

class World;

class Registry {
public:
    Registry() = default;
    ~Registry() = default;

    entity spawn_entity(void);
    entity entity_from_index(size_t i) const;
    void kill_entity(entity const &e);

    template<typename Component>
    sparse_array<Component> &register_component() {
        std::type_index key(typeid(Component));
        auto it = _arrays.find(key);

        if (it == _arrays.end()) {
            sparse_array<Component> arr;
            _arrays.emplace(key, arr);

            _erase.push_back([](Registry& r, entity e){
                auto& a = r.get_components<Component>();
                std::size_t idx = e.id();
                if (idx < a.size()) a.erase(idx);
            });

            it = _arrays.find(key);
        }

        return std::any_cast<sparse_array<Component> &>(it->second);
    }

    template<typename Component>
    sparse_array<Component> &get_components() {
        std::type_index key(typeid(Component));
        auto it = _arrays.find(key);
        if (it == _arrays.end()) throw std::runtime_error("Component not registered");
        return std::any_cast<sparse_array<Component> &>(it->second);
    }

    template<typename Component, typename... Params>
    typename sparse_array<Component>::reference_type
    emplace_component(entity const &to, Params&&... p)
    {
        auto& arr = register_component<Component>();
        return arr.emplace_at(to.id(), std::forward<Params>(p)...);
    }

    template<typename Component>
    typename sparse_array<Component>::reference_type
    add_component(entity const &to, Component const &c)
    {
        auto& arr = register_component<Component>();
        return arr.insert_at(to.id(), c);
    }

    template <typename Component>
    typename sparse_array<Component>::reference_type
    add_component(entity const &to, Component &&c)
    {
        auto& arr = register_component<Component>();
        return arr.insert_at(to.id(), std::forward<Component>(c));
    }

    template <typename Component>
    void remove_component(entity const &from) {
        auto& arr = get_components<Component>();
        arr.erase(from.id());
    }

private:
    std::unordered_map<std::type_index, std::any> _arrays;
    std::vector<std::function<void(Registry&, entity)>> _erase;

    EntityManager _em;
};

} // namespace ecs
