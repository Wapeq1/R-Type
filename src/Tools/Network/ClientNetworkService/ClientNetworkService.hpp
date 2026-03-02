// src/app/Client/Network/NetworkClient.hpp

#pragma once

#include "../NetworkStruct.hpp"
#include "../Serializer/Serializer.hpp"
#include <array>
#include <asio.hpp>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>
#include "../NetworkStruct.hpp"
#include "../Serializer/Serializer.hpp"

class NetworkClient {
    public:
        NetworkClient();
        ~NetworkClient();
        void disconnect();

        // === TCP Lobby ===
        bool connectTCP(const std::string &host, int port);
        bool recvTCP(Message &msg);
        bool sendTCP(const Message &msg);

        // === UDP Gameplay ===
        bool setupUDP(int localPort = 0, const std::string &localIp = "0.0.0.0");
        void startUDPReceive(
            std::function<void(const Message &, const asio::ip::udp::endpoint &)>
                onMessage);
        bool sendUDP(Message &msg, const asio::ip::udp::endpoint &target);
        void run();

        asio::io_context &getIOContext() { return _ctx; }

    private:
        asio::io_context _ctx;

        // TCP
        std::shared_ptr<asio::ip::tcp::socket> _tcpSocket;
        std::vector<uint8_t> _tcpBuffer;
        std::mutex _tcpMutex;
        MessageSerializer _serializer;

        // UDP
        uint32_t _udpSeqCounter = 0;
        std::thread _ioThread;
        asio::ip::udp::socket _udpSocket{_ctx};
        std::function<void(const Message &, const asio::ip::udp::endpoint &)>
            _onMessage;
        
        std::unordered_map<asio::ip::udp::endpoint, UdpRecvState> _udpRecvStates;

        // UDP handler
        bool processUdpMessage(const Message& msg, const asio::ip::udp::endpoint& sender);
        void handleUDPReceive(std::shared_ptr<std::array<char, 4096>> buffer,
                                asio::ip::udp::endpoint sender, std::error_code ec,
                                std::size_t bytes_transferred);
};
