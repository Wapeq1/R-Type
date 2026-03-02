// src/app/Server/Core/CoreManager.hpp

#include "../../../Tools/Lobby/LobbyServer/LobbyServer.hpp"
#include "../../../Tools/Network/ServerNetworkService/ServerNetworkService.hpp"
#include "../Utils/Error/Error.hpp"
#include "../Utils/StandardValue.hpp"
#include <functional>
#include <unordered_map>

class Core {
public:
  class CoreError : public Utils::Error {
  public:
    CoreError(Utils::ErrorType type);
    ~CoreError() = default;
  };

  Core(int ac, std::vector<std::string> av);
  ~Core() = default;

  void run();

  void setPath(std::string path);
  std::string getPath() const;
  void setPort(int port);
  int getPort() const;
  void setIp(std::string ip);
  std::string getIp() const;

private:
  void argument_handler(int ac, const std::vector<std::string> &av);
  void check_args();
  bool has_next_arg(int i, int ac) const;

  std::string _filepath;
  int _port;
  std::string _ip;
  std::unordered_map<std::string, std::function<void()>> _flags;
  NetworkServer _network;
  LobbyServer _lobbyServer;
  bool _running;
};
