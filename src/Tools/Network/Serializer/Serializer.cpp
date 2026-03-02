
#include "Serializer.hpp"

uint32_t MessageSerializer::calculateCrc32(const uint8_t *data, size_t len) {
    uint32_t crc = ~0u;
    while (len--) {
        crc ^= *data++;
        for (int i = 0; i < 8; i++)
        crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
    }
    return ~crc;
}

std::vector<uint8_t> MessageSerializer::serialize(const Message &msg) {
    std::vector<uint8_t> buf;

    std::vector<uint8_t> payloadToUse = msg.payload;
    bool compressed = false;
    if (!msg.payload.empty()) {
        std::vector<uint8_t> compressedPayload = compressRLE(msg.payload);
        if (compressedPayload.size() < msg.payload.size()) {
            payloadToUse = compressedPayload;
            compressed = true;
        }
    }

    uint32_t lenField = static_cast<uint32_t>(payloadToUse.size());
    if (compressed) lenField |= 0x80000000;

    // Length
    buf.push_back((lenField >> 24) & 0xFF);
    buf.push_back((lenField >> 16) & 0xFF);
    buf.push_back((lenField >> 8) & 0xFF);
    buf.push_back(lenField & 0xFF);

    // Sequence
    buf.push_back((msg.seq >> 24) & 0xFF);
    buf.push_back((msg.seq >> 16) & 0xFF);
    buf.push_back((msg.seq >> 8) & 0xFF);
    buf.push_back(msg.seq & 0xFF);

    // Payload
    buf.insert(buf.end(), payloadToUse.begin(), payloadToUse.end());

    // CRC
    uint32_t crc = calculateCrc32(buf.data(), buf.size());
    buf.push_back((crc >> 24) & 0xFF);
    buf.push_back((crc >> 16) & 0xFF);
    buf.push_back((crc >> 8) & 0xFF);
    buf.push_back(crc & 0xFF);

    return buf;
}

bool MessageSerializer::deserialize(const std::vector<uint8_t> &buffer, Message &msg) {
    if (buffer.size() < 12)
        return false;

    uint32_t rawLen = (buffer[0] << 24) | (buffer[1] << 16) |
                      (buffer[2] << 8) | buffer[3];
    bool isCompressed = (rawLen & 0x80000000) != 0;
    uint32_t payloadLen = rawLen & 0x7FFFFFFF;

    // Length
    if (buffer.size() < 4 + 4 + payloadLen + 4)
        return false;

    // Sequence
    msg.seq = (buffer[4] << 24) | (buffer[5] << 16) |
              (buffer[6] << 8) | buffer[7];

    // Payload
    std::vector<uint8_t> payloadData(buffer.begin() + 8,
                                     buffer.begin() + 8 + payloadLen);

    // CRC
    size_t crcOffset = 8 + payloadLen;
    msg.crc = (buffer[crcOffset] << 24) | (buffer[crcOffset + 1] << 16) |
              (buffer[crcOffset + 2] << 8) | buffer[crcOffset + 3];

    uint32_t calc = calculateCrc32(buffer.data(), 8 + payloadLen);
    if (calc != msg.crc)
        return false;

    if (isCompressed) {
        msg.payload = decompressRLE(payloadData, 0);
    } else {
        msg.payload = payloadData;
    }

    msg.length = static_cast<uint128_t>(msg.payload.size());
    return true;
}

std::vector<uint8_t>
MessageSerializer::compressRLE(const std::vector<uint8_t> &data) {
    std::vector<uint8_t> out;
    size_t n = data.size();
    size_t i = 0;

    while (i < n) {
        if (i + 2 < n && data[i] == data[i + 1] && data[i] == data[i + 2]) {
        size_t runStart = i;
        while (i + 1 < n && data[i] == data[i + 1] && (i - runStart) < 128) {
            i++;
        }
        int count = (i - runStart + 1);
        out.push_back(static_cast<uint8_t>(257 - count));
        out.push_back(data[runStart]);
        i++;
        } else {
        size_t litStart = i;
        while (i < n) {
            if (i + 2 < n && data[i] == data[i + 1] && data[i] == data[i + 2]) {
            break;
            }
            if ((i - litStart) >= 128)
            break;
            i++;
        }
        int count = (i - litStart);
        out.push_back(static_cast<uint8_t>(count - 1));
        for (size_t k = 0; k < count; k++) {
            out.push_back(data[litStart + k]);
        }
        }
    }
    return out;
}

std::vector<uint8_t>
MessageSerializer::decompressRLE(const std::vector<uint8_t> &data,
                                 uint32_t originalSize) {
    std::vector<uint8_t> out;
    size_t i = 0;
    size_t n = data.size();

    while (i < n) {
        uint8_t header = data[i++];
        if (header < 128) {
        int count = header + 1;
        for (int k = 0; k < count && i < n; k++) {
            out.push_back(data[i++]);
        }
        } else if (header > 128) {
        int count = 257 - header;
        if (i < n) {
            uint8_t val = data[i++];
            for (int k = 0; k < count; k++) {
            out.push_back(val);
            }
        }
        }
    }
    return out;
}
