#pragma once
#include <cstdint>
#include <vector>
#include <deque>
#include <unordered_map>
#include <asio.hpp>
#include <optional>

#if defined(__SIZEOF_INT128__)
using uint128_t = unsigned __int128;
#else
#include <boost/multiprecision/cpp_int.hpp>
using uint128_t = boost::multiprecision::uint128_t;
#endif

struct Message {
    uint128_t length;
    uint32_t seq;
    std::vector<uint8_t> payload;
    uint32_t crc;
};

struct UdpSendState {
    std::deque<std::vector<uint8_t>> pending;
    uint32_t seqCounter = 0;
};

struct UdpFragmentState {
    uint32_t msgId = 0;
    uint8_t totalParts = 0;
    bool active = false;
    uint8_t receivedCount = 0;
    std::vector<std::vector<uint8_t>> parts;
};

struct UdpRecvState {
    uint32_t expectedSeq = 0;

    static constexpr uint32_t WINDOW_SIZE = 32;

    std::unordered_map<uint32_t, Message> reorderBuffer;
    UdpFragmentState fragment;
};

struct EndpointKey {
    asio::ip::address addr;
    uint16_t port;

    bool operator==(const EndpointKey& other) const {
        return addr == other.addr && port == other.port;
    }
};

struct EndpointKeyHash {
    std::size_t operator()(const EndpointKey& k) const {
        return std::hash<std::string>()(k.addr.to_string()) ^ std::hash<uint16_t>()(k.port);
    }
};
