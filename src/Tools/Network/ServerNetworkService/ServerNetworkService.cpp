#include "ServerNetworkService.hpp"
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
// ClientSession
// ===================

ClientSession::ClientSession(asio::ip::tcp::socket socket,
                             NetworkServer &server)
    : _socket(std::move(socket)), _server(server) {}

void ClientSession::start() { doReadHeader(); }

void ClientSession::send(const Message &msg) {
    auto data = _serializer.serialize(msg);
    bool writeInProgress = !_writeQueue.empty();
    _writeQueue.push_back(data);
    if (!writeInProgress) {
        doWrite();
    }
}

void ClientSession::doReadHeader() {
    auto self(shared_from_this());
    asio::async_read(_socket, asio::buffer(_headerBuffer),
                    [this, self](std::error_code ec, std::size_t) {
                        if (!ec) {
                        uint32_t rawLen =
                            (static_cast<uint32_t>(_headerBuffer[0]) << 24) |
                            (static_cast<uint32_t>(_headerBuffer[1]) << 16) |
                            (static_cast<uint32_t>(_headerBuffer[2]) << 8) |
                            static_cast<uint32_t>(_headerBuffer[3]);
                        uint32_t payloadLen = rawLen & 0x7FFFFFFF;
                        doReadBody(static_cast<std::size_t>(4u + payloadLen + 4u));
                        } else {
                        _server.onClientDisconnectInternal(shared_from_this());
                        }
                    });
}

void ClientSession::doReadBody(std::size_t length) {
    auto self(shared_from_this());
    _bodyBuffer.resize(length);
    asio::async_read(_socket, asio::buffer(_bodyBuffer),
                    [this, self](std::error_code ec, std::size_t) {
                        std::cout << "[ServerNetworkService] Body read complete, size: " << _bodyBuffer.size() << " bytes" << std::endl;
                        if (!ec) {
                        std::vector<uint8_t> fullBuffer;
                        fullBuffer.reserve(4 + _bodyBuffer.size());
                        fullBuffer.insert(fullBuffer.end(),
                                            _headerBuffer.begin(),
                                            _headerBuffer.end());
                        fullBuffer.insert(fullBuffer.end(), _bodyBuffer.begin(),
                                            _bodyBuffer.end());

                        Message msg;
                        if (_serializer.deserialize(fullBuffer, msg)) {
                            _server.onMessageReceived(msg, shared_from_this());
                        } else {
                            System::Logger::instance().log(
                                System::LogType::CRC_ERROR,
                                "Deserialization error or invalid CRC");
                        }
                        doReadHeader();
                        } else {
                        _server.onClientDisconnectInternal(shared_from_this());
                        }
                    });
}

void ClientSession::doWrite() {
    auto self(shared_from_this());
    asio::async_write(_socket, asio::buffer(_writeQueue.front()),
                        [this, self](std::error_code ec, std::size_t) {
                        if (!ec) {
                            _writeQueue.pop_front();
                            if (!_writeQueue.empty()) {
                            doWrite();
                            }
                        } else {
                            _server.onClientDisconnectInternal(shared_from_this());
                        }
                        });
}

// ===================
// NetworkServer
// ===================

NetworkServer::NetworkServer() {}
NetworkServer::~NetworkServer() { disconnect(); }

void NetworkServer::disconnect() {
    _ctx.stop();
    if (_ioThread.joinable()) {
        _ioThread.join();
    }

    if (_acceptor.is_open()) {
        std::error_code ec;
        _acceptor.close(ec);
    }

    {
        std::lock_guard<std::mutex> lock(_tcpMutex);
        for (auto &client : _clients) {
        if (client->socket().is_open()) {
            std::error_code ec;
            client->socket().close(ec);
        }
        }
        _clients.clear();
    }

    if (_udpSocket.is_open()) {
        std::error_code ec;
        _udpSocket.close(ec);
    }
}

// ===================
// TCP Lobby
// ===================
void NetworkServer::setupTCP(int port) {
    try {
        asio::ip::tcp::endpoint ep(asio::ip::tcp::v4(), port);
        _acceptor.open(ep.protocol());
        _acceptor.set_option(asio::ip::tcp::acceptor::reuse_address(true));
        _acceptor.bind(ep);
        _acceptor.listen();
        System::Logger::instance().log(System::LogType::SERVER_STARTED,
                                    "TCP Acceptor listening on port " +
                                        std::to_string(port));
        startAccept();
    } catch (const std::exception &e) {
        System::Logger::instance().log(System::LogType::TCP_CONNECT_ERROR,
                                    "Failed to setup TCP: " +
                                        std::string(e.what()));
        throw;
    }
}

void NetworkServer::setupTCP(const std::string &ip, int port) {
    try {
        asio::ip::tcp::endpoint ep(asio::ip::make_address(ip), port);
        _acceptor.open(ep.protocol());
        _acceptor.set_option(asio::ip::tcp::acceptor::reuse_address(true));
        _acceptor.bind(ep);
        _acceptor.listen();
        System::Logger::instance().log(System::LogType::SERVER_STARTED,
                                    "TCP Acceptor listening on " + ip + ":" +
                                        std::to_string(port));
        startAccept();
    } catch (const std::exception &e) {
        System::Logger::instance().log(System::LogType::TCP_CONNECT_ERROR,
                                    "Failed to setup TCP: " +
                                        std::string(e.what()));
        throw;
    }
}

void NetworkServer::startAccept() {
    _acceptor.async_accept(
        [this](std::error_code ec, asio::ip::tcp::socket socket) {
            if (!ec) {
            auto newSession =
                std::make_shared<ClientSession>(std::move(socket), *this);
            {
                std::lock_guard<std::mutex> lock(_tcpMutex);
                _clients.push_back(newSession);
            }
            newSession->start();

            if (_onClientConnect) {
                _onClientConnect(newSession);
            }

            try {
                std::ostringstream oss;
                oss << newSession->socket().remote_endpoint();
                System::Logger::instance().log(System::LogType::CLIENT_CONNECTED,
                                            oss.str());
            } catch (...) {
            }
            }
            startAccept();
        });
}

void NetworkServer::setOnClientConnect(
    std::function<void(std::shared_ptr<ClientSession>)> onConnect) {
    _onClientConnect = onConnect;
}

void NetworkServer::setOnClientDisconnect(
    std::function<void(std::shared_ptr<ClientSession>)> onDisconnect) {
    _onClientDisconnect = onDisconnect;
}

void NetworkServer::startTCPReceive(
    std::function<void(const Message &, std::shared_ptr<ClientSession>)>
        onMessage) {
    _onTCPMessage = onMessage;
}

void NetworkServer::sendTCP(std::shared_ptr<ClientSession> client,
                            const Message &msg) {
    if (client) {
        client->send(msg);
    }
}

void NetworkServer::broadcastTCP(const Message &msg,
                                 std::shared_ptr<ClientSession> exclude) {
    std::lock_guard<std::mutex> lock(_tcpMutex);
    for (auto &client : _clients) {
        if (client != exclude) {
        client->send(msg);
        }
    }
}

void NetworkServer::onMessageReceived(const Message &msg,
                                      std::shared_ptr<ClientSession> session) {
    std::cout << "[NetworkServer] Message received from client: " << msg.payload.size() << " bytes" << std::endl;
    if (_onTCPMessage) {
        _onTCPMessage(msg, session);
    }
}

void NetworkServer::onClientDisconnectInternal(
    std::shared_ptr<ClientSession> session) {
    {
        std::lock_guard<std::mutex> lock(_tcpMutex);
        auto it = std::find(_clients.begin(), _clients.end(), session);
        if (it != _clients.end()) {
        _clients.erase(it);
        }
    }

    if (_onClientDisconnect) {
        _onClientDisconnect(session);
    }

    try {
        System::Logger::instance().log(System::LogType::CLIENT_DISCONNECTED,
                                    "Client disconnected");
    } catch (...) {
    }
}

// ===================
// UDP Gameplay
// ===================
void NetworkServer::setupUDP(int port) {
    asio::ip::udp::endpoint ep(asio::ip::udp::v4(), port);
    try {
        _udpSocket.open(ep.protocol());
        _udpSocket.bind(ep);
        scheduleUdpTick();
    } catch (const std::exception &e) {
        System::Logger::instance().log(System::LogType::UDP_SETUP_ERROR, e.what());
    }
}

void NetworkServer::setupUDP(const std::string &ip, int port) {
    try {
        asio::ip::udp::endpoint ep(asio::ip::make_address(ip), port);
        _udpSocket.open(ep.protocol());
        _udpSocket.bind(ep);
    } catch (const std::exception &e) {
        System::Logger::instance().log(System::LogType::UDP_SETUP_ERROR, e.what());
    }
}

void NetworkServer::startUDPReceive(
    std::function<void(const Message &, const asio::ip::udp::endpoint &)>
        onMessage) {
    _onUDPMessage = onMessage;
    auto buffer = std::make_shared<std::array<char, kUdpMaxPacketSize>>();
    auto sender = std::make_shared<asio::ip::udp::endpoint>();

    _udpSocket.async_receive_from(
        asio::buffer(*buffer), *sender,
        [this, buffer, sender](std::error_code ec, std::size_t bytes) {
            handleUDPReceive(buffer, *sender, ec, bytes);
        });
}

void NetworkServer::run() {
    _ioThread = std::thread([this]() {
        asio::steady_timer timer(_ctx, std::chrono::seconds(1));
        std::function<void(const std::error_code &)> heartbeat;
        heartbeat = [&](const std::error_code &ec) {
        if (!ec) {
            timer.expires_after(std::chrono::seconds(1));
            timer.async_wait(heartbeat);
        }
        };
        timer.async_wait(heartbeat);

        System::Logger::instance().log(System::LogType::CORE_STARTED,
                                    "IO Context running");
        _ctx.run();
        System::Logger::instance().log(System::LogType::CORE_STARTED,
                                    "IO Context finished");
    });
}

void NetworkServer::join() {
    if (_ioThread.joinable()) {
        _ioThread.join();
    }
}

bool NetworkServer::processUdpMessage(
    const Message& msg,
    const asio::ip::udp::endpoint& sender)
{
    auto& state = _udpRecvStates[makeEndpointKey(sender)];

    // if (msg.seq < state.expectedSeq) {
    //     return false;
    // }

    // if (msg.seq >= state.expectedSeq + UdpRecvState::WINDOW_SIZE) {
    //     return false;
    // }

    // if (msg.seq > state.expectedSeq) {
    //     state.reorderBuffer.emplace(msg.seq, msg);
    
    //     if (state.reorderBuffer.size() > UdpRecvState::WINDOW_SIZE / 2) {
    //         state.expectedSeq = msg.seq;
    //     }
    //     return false;
    // }

    if (_onUDPMessage) {
        _onUDPMessage(msg, sender);
    }
    state.expectedSeq++;

    while (true) {
        auto it = state.reorderBuffer.find(state.expectedSeq);
        if (it == state.reorderBuffer.end())
            break;

        if (_onUDPMessage) {
            _onUDPMessage(it->second, sender);
        }
        state.reorderBuffer.erase(it);
        state.expectedSeq++;
    }

    return true;
}


void NetworkServer::handleUDPReceive(
    std::shared_ptr<std::array<char, 4096>> buffer,
    asio::ip::udp::endpoint sender, std::error_code ec,
    std::size_t bytes_transferred) {
    if (ec) {
        std::ostringstream oss;
        oss << sender << " : " << ec.message();
        System::Logger::instance().log(System::LogType::RECEPTION_ERROR, oss.str());
        startUDPReceive(_onUDPMessage);
        return;
    }

    if (bytes_transferred == 0) {
        std::ostringstream oss;
        oss << "No bytes from " << sender;
        System::Logger::instance().log(System::LogType::RECEPTION_ERROR, oss.str());
        startUDPReceive(_onUDPMessage);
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
            startUDPReceive(_onUDPMessage);
            return;
        }

        auto& fragState = _udpRecvStates[makeEndpointKey(sender)].fragment;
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

        startUDPReceive(_onUDPMessage);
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

    startUDPReceive(_onUDPMessage);
}

void NetworkServer::sendUDP(Message &msg, const asio::ip::udp::endpoint &ep) {
    msg.seq = _udpSendStates[makeEndpointKey(ep)].seqCounter++;
    auto data = _serializer.serialize(msg);

    std::vector<std::vector<uint8_t>> datagrams;
    if (data.size() <= kUdpMaxPacketSize) {
        datagrams.push_back(std::move(data));
    } else {
        const size_t partCount = (data.size() + kUdpFragPayloadMax - 1) / kUdpFragPayloadMax;
        if (partCount > kUdpFragMaxParts) {
            System::Logger::instance().log(System::LogType::SENDING_ERROR,
                                        "Payload too large to fragment: " +
                                            std::to_string(data.size()));
            return;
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

    asio::post(_ctx, [this, ep, datagrams = std::move(datagrams)]() mutable {
        auto &state = _udpSendStates[makeEndpointKey(ep)];
        state.pending.clear();
        for (auto &packet : datagrams) {
            _udpSocket.send_to(asio::buffer(packet), ep);
            // state.pending.emplace_back(std::move(packet));
        }
    });
}


void NetworkServer::scheduleUdpTick() {
    _udpSendTimer.expires_after(UDP_SEND_INTERVAL);
    _udpSendTimer.async_wait([this](auto ec) {
        if (!ec) {
            flushUdp();
            scheduleUdpTick();
        }
    });
}

void NetworkServer::flushUdp() {
    for (auto& [epKey, state] : _udpSendStates) {
        asio::ip::udp::endpoint endpoint(epKey.addr, epKey.port);
        int sent = 0;
        while (!state.pending.empty() && sent < MAX_PACKETS_PER_TICK) {
            std::cout << "TAYJUKHFUEAOHJFIWF STILL SENDING?\n";
            _udpSocket.send_to(asio::buffer(state.pending.front()), endpoint);
            state.pending.pop_front();
            sent++;
        }
    }
}


EndpointKey NetworkServer::makeEndpointKey(const asio::ip::udp::endpoint& ep) {
    return EndpointKey{
        ep.address(),
        ep.port()
    };
}
