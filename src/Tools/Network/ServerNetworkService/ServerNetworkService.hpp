#pragma once

#include "../NetworkStruct.hpp"
#include "../Serializer/Serializer.hpp"
#include <array>
#include <asio.hpp>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <unordered_map>
#include <vector>

class NetworkServer;

class ClientSession : public std::enable_shared_from_this<ClientSession> {
    public:
        ClientSession(asio::ip::tcp::socket socket, NetworkServer &server);
        void start();
        void send(const Message &msg);
        asio::ip::tcp::socket &socket() { return _socket; }

    private:
        void doReadHeader();
        void doReadBody(std::size_t length);
        void doWrite();

        asio::ip::tcp::socket _socket;
        NetworkServer &_server;
        std::array<uint8_t, 4> _headerBuffer;
        std::vector<uint8_t> _bodyBuffer;
        std::deque<std::vector<uint8_t>> _writeQueue;
        MessageSerializer _serializer;
};

class NetworkServer {
    public:
        NetworkServer();
        ~NetworkServer();
        void disconnect();

        // === TCP Lobby ===
        void setupTCP(int port);
        void setupTCP(const std::string &ip, int port);
        void startAccept();

        // Callbacks
        void setOnClientConnect(
            std::function<void(std::shared_ptr<ClientSession>)> onConnect);
        void setOnClientDisconnect(
            std::function<void(std::shared_ptr<ClientSession>)> onDisconnect);
        void startTCPReceive(
            std::function<void(const Message &, std::shared_ptr<ClientSession>)>
                onMessage);

        void sendTCP(std::shared_ptr<ClientSession> client, const Message &msg);
        void broadcastTCP(const Message &msg,
                            std::shared_ptr<ClientSession> exclude = nullptr);

        // === UDP Gameplay ===
        void setupUDP(int port);
        void setupUDP(const std::string &ip, int port);
        void startUDPReceive(
            std::function<void(const Message &, const asio::ip::udp::endpoint &)>
                onMessage);
        void run();
        void join();
        void sendUDP(Message &msg, const asio::ip::udp::endpoint &target);

        // TCP Client Management
        const std::vector<std::shared_ptr<ClientSession>> &getClients() const {
            return _clients;
        }

        // Internal usage for ClientSession
        void onMessageReceived(const Message &msg,
                                std::shared_ptr<ClientSession> session);
        void onClientDisconnectInternal(std::shared_ptr<ClientSession> session);

    private:    
        // === ASIO context ===
        asio::io_context _ctx;

        // === TCP internal ===
        std::vector<std::shared_ptr<ClientSession>> _clients;
        asio::ip::tcp::acceptor _acceptor{_ctx};
        std::mutex _tcpMutex;

        std::function<void(std::shared_ptr<ClientSession>)> _onClientConnect;
        std::function<void(std::shared_ptr<ClientSession>)> _onClientDisconnect;
        std::function<void(const Message &, std::shared_ptr<ClientSession>)>
            _onTCPMessage;

        // === UDP internal ===
        std::thread _ioThread;
        asio::ip::udp::socket _udpSocket{_ctx};
        std::function<void(const Message &, const asio::ip::udp::endpoint &)>
            _onUDPMessage;
        MessageSerializer _serializer;
        asio::steady_timer _udpSendTimer{_ctx};

        static constexpr int MAX_PACKETS_PER_TICK = 32;

        std::unordered_map<EndpointKey, UdpSendState, EndpointKeyHash> _udpSendStates;
        std::unordered_map<EndpointKey, UdpRecvState, EndpointKeyHash> _udpRecvStates;

        static constexpr auto UDP_SEND_INTERVAL = std::chrono::milliseconds(33);

        EndpointKey makeEndpointKey(const asio::ip::udp::endpoint& ep);
        void scheduleUdpTick();
        void flushUdp();


        // UDP handler
        bool processUdpMessage(const Message& msg, const asio::ip::udp::endpoint& sender);
        void handleUDPReceive(std::shared_ptr<std::array<char, 4096>> buffer,
                                asio::ip::udp::endpoint sender, std::error_code ec,
                                std::size_t bytes_transferred);

                            };
