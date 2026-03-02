#pragma once
#include <unordered_map>
#include <typeindex>
#include <memory>
#include <stdexcept>
#include <utility>

namespace ecs {

class IResource {
public:
    virtual ~IResource() = default;
};

template<typename T>
class ResourceHolder : public IResource {
public:
    T value;

    template<typename... Args>
    ResourceHolder(Args&&... args)
        : value(std::forward<Args>(args)...) {}
};

class Resources {
public:
    template<typename T, typename... Args>
    T& emplace(Args&&... args) {
        auto ptr = std::make_unique<ResourceHolder<T>>(std::forward<Args>(args)...);
        T& ref = ptr->value;
        resources[typeid(T)] = std::move(ptr);
        return ref;
    }

    template<typename T>
    bool has(void) {
        if (resources.find(typeid(T)) != resources.end())
            return true;
        return false;
    }

    template<typename T>
    T &get(void) {
        auto it = resources.find(typeid(T));
        if (it == resources.end())
            throw std::runtime_error("Resource not found");
        return static_cast<ResourceHolder<T>*>(it->second.get())->value;
    }

private:
    std::unordered_map<std::type_index, std::unique_ptr<IResource>> resources;
};

}
