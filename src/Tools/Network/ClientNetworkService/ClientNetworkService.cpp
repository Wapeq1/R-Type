#include "ClientNetworkService.hpp"
#include "../../../Tools/Log/Logger.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>

namespace {
constexpr size_t kUdpMaxPacketSize = 4096;
constexpr uint8_t kUdpFragMagic0 = 0xFA;
constexpr uint8_t kUdpFragMagic1 = 0xCE;
constexpr size_t kUdpFragHeaderSize = 8;
constexpr size_t kUdpFragPayloadMax = kUdpMaxPacketSize - kUdpFragHeaderSize;
constexpr uint8_t kUdpFragMaxParts = 32;

struct UdpFragmentHeader {
    uint32_t msgId = 0;
    uint8_t partIndex = 0;
    uint8_t partCount = 0;
};

bool parseUdpFragmentHeader(const std::vector<uint8_t>& data, UdpFragmentHeader& header) {
    if (data.size() < kUdpFragHeaderSize) {
        return false;
    }
    if (data[0] != kUdpFragMagic0 || data[1] != kUdpFragMagic1) {
        return false;
    }
    header.msgId = (static_cast<uint32_t>(data[2]) << 24) |
                   (static_cast<uint32_t>(data[3]) << 16) |
                   (static_cast<uint32_t>(data[4]) << 8) |
                   static_cast<uint32_t>(data[5]);
    header.partIndex = data[6];
    header.partCount = data[7];
    return true;
}

std::vector<uint8_t> buildUdpFragment(const std::vector<uint8_t>& data,
                                      uint32_t msgId,
                                      uint8_t partIndex,
                                      uint8_t partCount,
                                      size_t offset,
                                      size_t size) {
    std::vector<uint8_t> fragment;
    fragment.reserve(kUdpFragHeaderSize + size);
    fragment.push_back(kUdpFragMagic0);
    fragment.push_back(kUdpFragMagic1);
    fragment.push_back((msgId >> 24) & 0xFF);
    fragment.push_back((msgId >> 16) & 0xFF);
    fragment.push_back((msgId >> 8) & 0xFF);
    fragment.push_back(msgId & 0xFF);
    fragment.push_back(partIndex);
    fragment.push_back(partCount);
    fragment.insert(fragment.end(), data.begin() + offset, data.begin() + offset + size);
    return fragment;
}

void resetUdpFragmentState(UdpFragmentState& state, uint32_t msgId, uint8_t totalParts) {
    state.msgId = msgId;
    state.totalParts = totalParts;
    state.active = true;
    state.receivedCount = 0;
    state.parts.assign(totalParts, {});
}

void clearUdpFragmentState(UdpFragmentState& state) {
    state.msgId = 0;
    state.totalParts = 0;
    state.active = false;
    state.receivedCount = 0;
    state.parts.clear();
}

std::string uint128ToString(uint128_t value) {
    if (value == 0) {
        return "0";
    }
    std::string out;
    while (value > 0) {
        uint128_t digit = value % 10;
        out.push_back(static_cast<char>('0' + static_cast<unsigned int>(digit)));
        value /= 10;
    }
    std::reverse(out.begin(), out.end());
    return out;
}
} // namespace

// ===================
// Constructor / Destructor
// ===================
NetworkClient::NetworkClient() {}
NetworkClient::~NetworkClient() { disconnect(); }

void NetworkClient::disconnect() {
    _ctx.stop();
    if (_ioThread.joinable()) {
        _ioThread.join();
}

if (_tcpSocket && _tcpSocket->is_open()) {
	std::error_code ec;
	_tcpSocket->shutdown(asio::ip::tcp::socket::shutdown_both, ec);
	if (ec)
		System::Logger::instance().log(System::LogType::SOCKET_SHUTDOWN_ERROR, ec.message());
	_tcpSocket->close(ec);
	if (ec)
		System::Logger::instance().log(System::LogType::SOCKET_CLOSE_ERROR, ec.message());
}

if (_udpSocket.is_open()) {
	std::error_code ec;
	_udpSocket.close(ec);
	if (ec)
		System::Logger::instance().log(System::LogType::SOCKET_CLOSE_ERROR, ec.message());
}
}

// ===================
// TCP Lobby
// ===================
bool NetworkClient::connectTCP(const std::string &host, int port)
{
    try {
        asio::ip::tcp::resolver resolver(_ctx);
        auto endpoints = resolver.resolve(host, std::to_string(port));
        _tcpSocket = std::make_shared<asio::ip::tcp::socket>(_ctx);
        asio::connect(*_tcpSocket, endpoints);
        System::Logger::instance().log(System::LogType::CLIENT_CONNECTED, host);
        return true;
    } catch (std::exception &e) {
        System::Logger::instance().log(System::LogType::TCP_CONNECT_ERROR, e.what());
        return false;
    }
}

bool NetworkClient::recvTCP(Message &msg)
{
    while (true) {
        {
        std::lock_guard<std::mutex> lock(_tcpMutex);
        if (_tcpBuffer.size() >= 4) {
            uint32_t rawLen =
                (static_cast<uint32_t>(_tcpBuffer[0]) << 24) |
                (static_cast<uint32_t>(_tcpBuffer[1]) << 16) |
                (static_cast<uint32_t>(_tcpBuffer[2]) << 8) |
                static_cast<uint32_t>(_tcpBuffer[3]);
            uint32_t payloadLen = rawLen & 0x7FFFFFFF;
            size_t total = 4 + 4 + payloadLen + 4;

            if (_tcpBuffer.size() >= total) {
                std::vector<uint8_t> packet(_tcpBuffer.begin(),
                                            _tcpBuffer.begin() + total);
                bool success = _serializer.deserialize(packet, msg);

                _tcpBuffer.erase(_tcpBuffer.begin(), _tcpBuffer.begin() + total);

                return success;
            }
        }
        }

        std::array<char, 4096> tmp;
        std::error_code ec;
        size_t bytes_read = _tcpSocket->read_some(asio::buffer(tmp), ec);

        if (ec) {
            return false;
        }

        {
            std::lock_guard<std::mutex> lock(_tcpMutex);
            _tcpBuffer.insert(_tcpBuffer.end(), tmp.begin(),
                                tmp.begin() + bytes_read);
        }
    }
}

bool NetworkClient::sendTCP(const Message &msg) {
    std::cout << "[NetworkClient] Sending TCP message  id: " << msg.seq << std::endl;
    auto data = _serializer.serialize(msg);
    std::error_code ec;
    asio::write(*_tcpSocket, asio::buffer(data), ec);
    return !ec;
}

// ===================
// UDP Gameplay
// ===================
bool NetworkClient::setupUDP(int localPort, const std::string &localIp) {
    try {
    	asio::ip::udp::endpoint ep(asio::ip::make_address(localIp), localPort);
    	_udpSocket.open(ep.protocol());
    	_udpSocket.bind(ep);
    	return true;
    } catch (std::exception &e) {
    	System::Logger::instance().log(System::LogType::UDP_SETUP_ERROR, e.what());
    	return false;
    }
}

void NetworkClient::startUDPReceive(
    std::function<void(const Message &, const asio::ip::udp::endpoint &)> onMessage) {
    _onMessage = onMessage;
    auto buffer = std::make_shared<std::array<char, kUdpMaxPacketSize>>();
    auto sender = std::make_shared<asio::ip::udp::endpoint>();

    _udpSocket.async_receive_from(
        asio::buffer(*buffer), *sender,
        [this, buffer, sender](std::error_code ec,
                                std::size_t bytes_transferred) {
            handleUDPReceive(buffer, *sender, ec, bytes_transferred);
        });
}

void NetworkClient::run() {
    _ioThread = std::thread([this]() { _ctx.run(); });
}

bool NetworkClient::processUdpMessage(
    const Message& msg,
    const asio::ip::udp::endpoint& sender)
{
    auto& state = _udpRecvStates[sender];

    // if (msg.seq < state.expectedSeq) {
    //     return false;
    // }

    // if (msg.seq >= state.expectedSeq + UdpRecvState::WINDOW_SIZE) {
    //     return false;
    // }

    // if (msg.seq != state.expectedSeq) {
    //     state.reorderBuffer.emplace(msg.seq, msg);
    //     return false;
    // }

    if (_onMessage) {
        _onMessage(msg, sender);
    }
    state.expectedSeq++;

    while (true) {
        auto it = state.reorderBuffer.find(state.expectedSeq);
        if (it == state.reorderBuffer.end())
            break;

        if (_onMessage) {
            _onMessage(it->second, sender);
        }
        state.reorderBuffer.erase(it);
        state.expectedSeq++;
    }

    return true;
}

void NetworkClient::handleUDPReceive(
	std::shared_ptr<std::array<char, 4096>> buffer,
	asio::ip::udp::endpoint sender, std::error_code ec,
	std::size_t bytes_transferred)
{
    // std::cout << "[INFO] UDP packet received from " << sender << std::endl;
    if (ec) {
        std::ostringstream oss;
        oss << sender << " : " << ec.message();
        System::Logger::instance().log(System::LogType::RECEPTION_ERROR, oss.str());
        startUDPReceive(_onMessage);
        return;
    }

    if (bytes_transferred == 0) {
        std::ostringstream oss;
        oss << "No bytes from " << sender;
        System::Logger::instance().log(System::LogType::RECEPTION_ERROR, oss.str());
        startUDPReceive(_onMessage);
        return;
    }

    std::ostringstream ossSender;
    ossSender << sender;
    System::Logger::instance().log(System::LogType::PACKET_RECEIVED,
                                    ossSender.str(), bytes_transferred);

    std::vector<uint8_t> data(buffer->begin(),
                                buffer->begin() + bytes_transferred);

    UdpFragmentHeader fragHeader;
    if (parseUdpFragmentHeader(data, fragHeader)) {
        if (fragHeader.partCount == 0 ||
            fragHeader.partCount > kUdpFragMaxParts ||
            fragHeader.partIndex >= fragHeader.partCount) {
            startUDPReceive(_onMessage);
            return;
        }

        auto& fragState = _udpRecvStates[sender].fragment;
        if (!fragState.active || fragState.msgId != fragHeader.msgId ||
            fragState.totalParts != fragHeader.partCount) {
            resetUdpFragmentState(fragState, fragHeader.msgId, fragHeader.partCount);
        }

        auto payloadBegin = data.begin() + kUdpFragHeaderSize;
        auto& partSlot = fragState.parts[fragHeader.partIndex];
        if (partSlot.empty()) {
            partSlot.assign(payloadBegin, data.end());
            fragState.receivedCount++;
        }

        if (fragState.receivedCount == fragState.totalParts) {
            std::vector<uint8_t> full;
            size_t totalSize = 0;
            for (const auto& part : fragState.parts) {
                totalSize += part.size();
            }
            full.reserve(totalSize);
            for (const auto& part : fragState.parts) {
                full.insert(full.end(), part.begin(), part.end());
            }
            clearUdpFragmentState(fragState);

            Message msg;
            if (_serializer.deserialize(full, msg)) {
                System::Logger::instance().log(System::LogType::MESSAGE_RECEIVED,
                                            ossSender.str(),
                                            "Size=" + uint128ToString(msg.length));
                processUdpMessage(msg, sender);
            } else {
                System::Logger::instance().log(System::LogType::CRC_ERROR, "UDP fragment reassembly");
            }
        }

        startUDPReceive(_onMessage);
        return;
    }

    Message msg;
    if (_serializer.deserialize(data, msg)) {
        System::Logger::instance().log(System::LogType::MESSAGE_RECEIVED,
                                    ossSender.str(),
                                    "Size=" + uint128ToString(msg.length));

        processUdpMessage(msg, sender);
    } else {
        System::Logger::instance().log(System::LogType::CRC_ERROR, "UDP packet");
    }

    startUDPReceive(_onMessage);
}

bool NetworkClient::sendUDP(Message &msg, const asio::ip::udp::endpoint &target)
{
    msg.seq = _udpSeqCounter++;
    auto data = _serializer.serialize(msg);
    std::vector<std::vector<uint8_t>> datagrams;

    if (data.size() <= kUdpMaxPacketSize) {
        datagrams.push_back(std::move(data));
    } else {
        const size_t partCount = (data.size() + kUdpFragPayloadMax - 1) / kUdpFragPayloadMax;
        if (partCount > kUdpFragMaxParts) {
            std::cout << "[ERROR] sendUDP payload too large to fragment: " << data.size() << " bytes" << std::endl;
            return false;
        }

        for (size_t partIndex = 0; partIndex < partCount; ++partIndex) {
            const size_t offset = partIndex * kUdpFragPayloadMax;
            const size_t size = std::min(kUdpFragPayloadMax, data.size() - offset);
            datagrams.push_back(buildUdpFragment(
                data,
                msg.seq,
                static_cast<uint8_t>(partIndex),
                static_cast<uint8_t>(partCount),
                offset,
                size
            ));
        }
    }

    bool ok = true;
    for (auto& packet : datagrams) {
        std::error_code ec;
        _udpSocket.send_to(asio::buffer(packet), target, 0, ec);
        // if (ec) {
        //     ok = false;
        //     std::cout << "[ERROR] sendUDP failed: " << ec.message() << std::endl;
        // } else {
        //     std::cout << "[INFO] sendUDP sent " << packet.size() << " bytes from "
        //             << _udpSocket.local_endpoint() << " to " << target << std::endl;
        // }
    }
    return ok;
}
