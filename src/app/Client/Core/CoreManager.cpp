// src/app/Client/Core/CoreManager.cpp

#include "CoreManager.hpp"

Core::Core(int ac, std::vector<std::string> av) {
    try {
        System::Logger::instance().initLogger(System::LogMode::TERMINAL);
        _port = DEFAULT_PORT;
        _ip = DEFAULT_IP;
        _udpRunning = false;

        _flags = {
            {"-d", []() {
            System::Logger::instance().addToDisplay(System::LogLevel::L_DEBUG);
            }},
            {"-debug",
            []() {
            System::Logger::instance().addToDisplay(System::LogLevel::L_DEBUG);
            }},
            {"-w",
            []() {
            System::Logger::instance().addToDisplay(System::LogLevel::L_WARNING);
            }},
            {"-warning",
            []() {
            System::Logger::instance().addToDisplay(System::LogLevel::L_WARNING);
            }},
            {"-e",
            []() {
            System::Logger::instance().addToDisplay(System::LogLevel::L_ERROR);
            }},
            {"-error",
            []() {
            System::Logger::instance().addToDisplay(System::LogLevel::L_ERROR);
            }},
            {"-v", []() { System::Logger::instance().addAllLevelsToDisplay(); }},
            {"-verbose",
            []() { System::Logger::instance().addAllLevelsToDisplay(); }},
            {"-help",
            []() {
            Utils::Writer::writeHelp();
            exit(0);
            }},
            {"-h",
            []() {
            Utils::Writer::writeHelp();
            exit(0);
            }},
        };

        argument_handler(ac, av);
        System::Logger::instance().log(LogType::PARSING_DONE);

    } catch (Core::CoreError &e) {
        System::Logger::instance().log(LogType::PARSING_FAILED);
        throw Core::CoreError(Utils::INVALID_ARGUMENTS);
    }
}

Core::~Core() {
    _udpRunning = false;
    _gameStartRequested = false;
    if (_gameInstance) {
        _gameInstance->stop();
    }
    _network.disconnect();
    if (_udpThread.joinable()) {
        _udpThread.join();
    }
}

Core::CoreError::CoreError(Utils::ClientErrorType type) : Error(type) {}

void Core::argument_handler(int ac, const std::vector<std::string> &av) {
    for (int i = 1; i < ac; i++) {
        const std::string &arg = av[i];

        if (arg == "-p" || arg == "-i") {
        if (!has_next_arg(i, ac)) {
            Utils::Writer::badArguments();
            continue;
        }
        if (arg == "-p")
            _port = std::stoi(av[++i]);
        if (arg == "-i")
            _ip = av[++i];
        continue;
        }

        auto it = _flags.find(arg);
        if (it != _flags.end())
        it->second();
    }
    check_args();
}

void Core::check_args() {
    if (_port < 1 || _port > 65535)
        throw Core::CoreError(Utils::INVALID_PORT);

    std::regex regex(
        R"(^(25[0-5]|2[0-4]\d|1\d{2}|\d{1,2})\.(25[0-5]|2[0-4]\d|1\d{2}|\d{1,2})\.(25[0-5]|2[0-4]\d|1\d{2}|\d{1,2})\.(25[0-5]|2[0-4]\d|1\d{2}|\d{1,2})$)");
    if (!std::regex_match(_ip, regex))
        throw Core::CoreError(Utils::INVALID_IP);
}

bool Core::has_next_arg(int i, int ac) const { return (i + 1) < ac; }

void Core::setPort(int port) { _port = port; }

int Core::getPort() const { return _port; }

void Core::runUdpClient(int port, std::string username, int gameID) {
    std::cout << "[Core] Starting UDP client on port " << port << "..." << std::endl;
    
    if (!_network.setupUDP(0, "0.0.0.0")) {
        std::cerr << "Failed to setup UDP connection: " << std::endl;
        return;
    }

    _gameInstance = GameFactory::instance().createGame(gameID);
    if (!_gameInstance) {
        std::cerr << "Failed to create game with ID: " << 1 << std::endl;
        return;
    }

    _network.startUDPReceive(
        [this](const Message &msg, const asio::ip::udp::endpoint &endpoint) {
            _gameInstance->handleUDPMessage(msg, endpoint);
        }
    );

    _network.run();
    
    asio::ip::udp::endpoint serverEndpoint(
                asio::ip::make_address(_ip), 
                port
            );
            
    // Send UDP handshake to identify ourselves
    Message handshake;
    handshake.payload.push_back(0x11); // UDP_HANDSHAKE message type
    
    // Include some identifier (e.g., session ID or pseudo)
    // For simplicity, let's use the pseudo as identifier
    handshake.payload.insert(handshake.payload.end(), 
                             username.begin(), username.end());
    
    handshake.length = static_cast<uint128_t>(handshake.payload.size());
    handshake.crc = 0;
    
    if (_network.sendUDP(handshake, serverEndpoint)) {
        std::cout << "[Client] UDP handshake sent!" << std::endl;
    }
    _gameStartRequested = true;

    std::cout << "_gameStartRequested has been set to true!!!!!!!!" << std::endl;
}


// when game ending instead of joining threads
// and ending program, make the lobby reopen!
void Core::run() {
    try {
        System::Logger::instance().log(LogType::CORE_STARTED);
    // start:
        _lobbyClient.setIP(_ip);
        _lobbyClient.setPort(_port);
        _lobbyClient.onGameStart([this](int udpPort, std::string username, int gameID) {
            std::cout << "[Core] Game started callback received with UDP port: " << udpPort << std::endl;
            if (_udpRunning)
                return;

            _udpRunning = true;
            _gameUdpPort = udpPort;
            _udpThread = std::thread(&Core::runUdpClient, this, udpPort, username, gameID);
            _gameStartRequested = true;
        });
        _lobbyClient.run();
        if (_gameStartRequested.load()) {
            asio::ip::udp::endpoint server_endpoint(asio::ip::make_address(_ip), _gameUdpPort);
            _gameInstance->start(&_network, server_endpoint, false); // false = isClient
            // goto start;
        }
        if (_udpThread.joinable())
            _udpThread.join();
        System::Logger::instance().log(LogType::CORE_STOPPED);
    } catch (Core::CoreError &e) {
        System::Logger::instance().log(LogType::CORE_RUNNING_FAILED);
        throw Core::CoreError(Utils::CORE_ERROR);
    }
}
