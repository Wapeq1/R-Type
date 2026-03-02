#pragma once

#include <vector>
#include <cstdint>
#include <cstring>

namespace net {

template<typename T>
void write(std::vector<uint8_t>& buf, const T& value) {
    size_t offset = buf.size();
    buf.resize(offset + sizeof(T));
    std::memcpy(buf.data() + offset, &value, sizeof(T));
}

template<typename T>
bool read(const std::vector<uint8_t>& buf, size_t& offset, T& out) {
    if (offset + sizeof(T) > buf.size())
        return false;
    std::memcpy(&out, buf.data() + offset, sizeof(T));
    offset += sizeof(T);
    return true;
}

inline void writeString(std::vector<uint8_t>& buf, const std::string& s) {
    uint32_t len = static_cast<uint32_t>(s.size());
    net::write(buf, len);

    size_t offset = buf.size();
    buf.resize(offset + len);
    std::memcpy(buf.data() + offset, s.data(), len);
}

inline bool readString(const std::vector<uint8_t>& buf, size_t& offset, std::string& out) {
    uint32_t len;
    if (!net::read(buf, offset, len))
        return false;

    if (offset + len > buf.size())
        return false;

    out.assign(reinterpret_cast<const char*>(buf.data() + offset), len);
    offset += len;
    return true;
}

} // namespace net
