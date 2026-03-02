#pragma once

#include "../NetworkStruct.hpp"
#include <cstdint>
#include <vector>

class MessageSerializer {
public:
    uint32_t calculateCrc32(const uint8_t *data, size_t len);
    std::vector<uint8_t> serialize(const Message &msg);
    bool deserialize(const std::vector<uint8_t> &buffer, Message &msg);

    private:
    std::vector<uint8_t> compressRLE(const std::vector<uint8_t> &data);
    std::vector<uint8_t> decompressRLE(const std::vector<uint8_t> &data,
                                        uint32_t originalSize);
};