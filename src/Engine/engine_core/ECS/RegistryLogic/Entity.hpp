#pragma once
#include <cstddef>
#include <vector>

namespace ecs {

class EntityManager;

class entity {
public:
    operator std::size_t(void) const noexcept;

    std::size_t id(void) const noexcept;
    bool valid(void) const noexcept;

private:
    explicit entity(std::size_t id = static_cast<std::size_t>(-1)): _id(id) {}
    
    std::size_t _id;

    friend class EntityManager;
};

class EntityManager {
public:
    entity create(void);

    void destroy(entity e);

    size_t alive_count(void) const;

    entity entityForIndex(size_t id) const;

private:
    std::size_t _next = 0;
    std::vector<entity> _free;
};

} // namespace ecs
