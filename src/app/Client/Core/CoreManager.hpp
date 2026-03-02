// src/app/Client/Core/CoreManager.hpp

#include "../../../Tools/Log/Logger.hpp"
#include "../../../Tools/Network/ClientNetworkService/ClientNetworkService.hpp"
#include "../Utils/Error/Error.hpp"
#include "../Utils/Parser/Parser.hpp"
#include "../Utils/StandardValue.hpp"
#include "../../../Tools/Lobby/LobbyClient/LobbyClient.hpp"
#include "../Utils/Writer/Writer.hpp"

#include "../GameInstances/GameInstance.hpp"
#include "../../Tools/Lobby/GameInstances/GameFactory.hpp"

#include <atomic>
#include <functional>
#include <regex>
#include <thread>
#include <unordered_map>

#if !defined(_WIN32)
#include <pthread.h>
#endif

class Core {
    public:
        class CoreError : public Utils::Error {
        public:
        CoreError(Utils::ClientErrorType type);
        ~CoreError() = default;
        };

        Core(int ac, std::vector<std::string> av);
        ~Core();

        void run();

        void setPort(int port);
        int getPort() const;
    private:
        void argument_handler(int ac, const std::vector<std::string> &av);
        void check_args();
        bool has_next_arg(int i, int ac) const;

        std::string _ip;
        int _port;
        std::unordered_map<std::string, std::function<void()>> _flags;
#if defined(_WIN32)
        std::thread _thread;
#else
        pthread_t _thread;
#endif
        NetworkClient _network;
        LobbyClient _lobbyClient;

        std::thread _udpThread;
        std::atomic<bool> _udpRunning{false};
        std::atomic<bool> _gameStartRequested{false};
        std::unique_ptr<IGameInstance> _gameInstance;
        int _gameUdpPort{0};

        void runUdpClient(int port, std::string username, int gameID);
};
