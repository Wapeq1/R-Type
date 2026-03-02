// src/app/Server/Core/CoreManager.cpp

#include "CoreManager.hpp"
#include "../../../Tools/Log/Logger.hpp"
#include "../Utils/Parser/Parser.hpp"
#include "../Utils/Writer/Writer.hpp"
#include <chrono>
#include <thread>
#include <regex>

Core::Core(int ac, std::vector<std::string> av) : _lobbyServer(_network) {
  try {
    System::Logger::instance().initLogger(System::LogMode::TERMINAL);
    _port = DEFAULT_PORT;
    _ip = "0.0.0.0";
    _filepath = "";

    _flags = {
        {"-d",
         []() {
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
    System::Logger::instance().log(System::LogType::PARSING_DONE);

  } catch (Core::CoreError &e) {
    System::Logger::instance().log(System::LogType::PARSING_FAILED);
    throw Core::CoreError(Utils::INVALID_ARGUMENTS);
  }
}

Core::CoreError::CoreError(Utils::ErrorType type) : Error(type) {}

void Core::argument_handler(int ac, const std::vector<std::string> &av) {
  for (int i = 1; i < ac; i++) {
    const std::string &arg = av[i];

    if (arg == "-f" || arg == "-p" || arg == "-i") {
      if (!has_next_arg(i, ac)) {
        Utils::Writer::badArguments();
        continue;
      }

      if (arg == "-f")
        _filepath = av[++i];
      else if (arg == "-p")
        _port = std::stoi(av[++i]);
      else if (arg == "-i")
        _ip = av[++i];

      continue;
    }

    auto it = _flags.find(arg);
    if (it != _flags.end())
      it->second();
  }

  check_args();
  if (!_filepath.empty()) {
    Utils::Parser::openfile(_filepath);
  }
}

void Core::check_args() {
  if (_port < 1 || _port > 65535)
    throw Core::CoreError(Utils::INVALID_PORT);

  std::regex regex(
      R"(^(25[0-5]|2[0-4]\d|1\d{2}|\d{1,2})\.(25[0-5]|2[0-4]\d|1\d{2}|\d{1,2})\.(25[0-5]|2[0-4]\d|1\d{2}|\d{1,2})\.(25[0-5]|2[0-4]\d|1\d{2}|\d{1,2})$)");
  if (!std::regex_match(_ip, regex))
    throw Core::CoreError(Utils::INVALID_ARGUMENTS);

  if (!_filepath.empty()) {
    std::ifstream file(_filepath);
    if (!file.is_open())
      throw Core::CoreError(Utils::INVALID_FILE);
  }
}

bool Core::has_next_arg(int i, int ac) const { return (i + 1) < ac; }

void Core::run() {
  try {
    System::Logger::instance().log(System::LogType::CORE_STARTED);

    _network.setupTCP(_ip, _port);

    // UDP is now handled by Rooms

    System::Logger::instance().log(System::LogType::SERVER_STARTED,
                                   "Server initialized on " + _ip + ":" +
                                       std::to_string(_port) + " (TCP)");

    _lobbyServer.start();

    _network.run();
    _running = true;

    while (_running) {
      // Main Server Loop
      // The CoreManager just keeps the application alive.
      // Game loops are now handled by individual Rooms.

      std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    _network.join();

    System::Logger::instance().log(System::LogType::CORE_STOPPED);

  } catch (Core::CoreError &e) {
    System::Logger::instance().log(System::LogType::CORE_RUNNING_FAILED);
    throw Core::CoreError(Utils::CORE_ERROR);
  }
}

void Core::setIp(std::string ip) { _ip = ip; }
std::string Core::getIp() const { return _ip; }
