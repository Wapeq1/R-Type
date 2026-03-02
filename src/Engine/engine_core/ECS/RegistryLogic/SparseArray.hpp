#pragma once
#include <vector>
#include <optional>
#include <cstddef>
#include <utility>
#include <stdexcept>

namespace ecs {

template<typename Component>
class sparse_array {
public:
    using value_type            = std::optional<Component>;
    using reference_type        = value_type&;
    using const_reference_type  = const value_type&;
    using container_t           = std::vector<value_type>;
    using size_type             = typename container_t::size_type;
    using iterator              = typename container_t::iterator;
    using const_iterator        = typename container_t::const_iterator;

public:
    sparse_array() = default;
    sparse_array(const sparse_array&) = default;
    sparse_array(sparse_array&&) noexcept = default;
    sparse_array& operator=(const sparse_array&) = default;
    sparse_array& operator=(sparse_array&&) noexcept = default;
    ~sparse_array() = default;

    // Resize if needed and return reference to optional
    reference_type operator[](size_type idx) {
        if (idx >= _data.size())
            _data.resize(idx + 1);    // allocate empty optionals up to idx
        return _data[idx];
    }

    const_reference_type operator[](size_type idx) const {
        if (idx >= _data.size())
            throw std::out_of_range("sparse_array const operator[] out of range");
        return _data[idx];
    }

    iterator begin() { return _data.begin(); }
    const_iterator begin() const { return _data.begin(); }
    const_iterator cbegin() const { return _data.cbegin(); }

    iterator end() { return _data.end(); }
    const_iterator end() const { return _data.end(); }
    const_iterator cend() const { return _data.cend(); }

    size_type size() const noexcept  {
        return _data.size();
    }

    // Insert (copy)
    reference_type insert_at(size_type pos, const Component& c) {
        if (pos >= _data.size())
            _data.resize(pos + 1);
        _data[pos] = c;        // copy into optional
        return _data[pos];
    }

    // Insert (move)
    reference_type insert_at(size_type pos, Component&& c) {
        if (pos >= _data.size())
            _data.resize(pos + 1);
        _data[pos] = std::move(c);
        return _data[pos];
    }

    // Emplace — without allocator complexity.
    // Simply constructs a new component using std::optional's emplace().
    template<typename... Params>
	reference_type emplace_at(size_type pos, Params&&... params) {
        if (pos >= _data.size())
            _data.resize(pos + 1);
        _data[pos].emplace(std::forward<Params>(params)...);
        return _data[pos];
    }


    void erase(size_type pos) {
        if (pos < _data.size())
            _data[pos].reset();
    }

    // Return index of an optional reference from inside the array.
    // This works because optional storage is contiguous.
    size_type get_index(const_reference_type ref) const {
        return static_cast<size_type>(&ref - &_data[0]);
    }

private:
    container_t _data;
};

}
