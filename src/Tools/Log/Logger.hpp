/*
** EPITECH PROJECT, 2025
** From StarT
** File description:
** Logger.hpp
*/

#pragma once

#include "LoggerEnums.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace System {
class Logger {
    public:
        // ================================================================
        // Singleton Pattern
        // ================================================================

        static Logger &instance() {
            static Logger instance;
            return instance;
        }
        Logger(const Logger &) = delete;
        Logger &operator=(const Logger &) = delete;

        // ================================================================
        // Configuration & Initialization
        // ================================================================

        void initLogger(LogMode mode);
        void setLogMode(LogMode mode);
        LogMode getLogMode() const;

        // ================================================================
        // Level Management
        // ================================================================

        void addToDisplay(LogLevel level);
        void removeToDisplay(LogLevel level);
        void addAllLevelsToDisplay();
        void removeAllLevelsToDisplay();
        std::vector<std::string> getLogLevels();

        // ================================================================
        // Logging Interface
        // ================================================================

        template <typename... Args> void log(LogType type, Args &&...args) {
            if (!shouldDisplay(type) || !isExisting(type))
                return;

            const std::string &msg = _messages[type];
            std::string finalMsg = formatMessage(msg, std::forward<Args>(args)...);

            if (_mode == LogMode::FILE)
                _file << finalMsg << std::endl;
            else
                std::cout << finalMsg << std::endl;
        }

    private:
        // ================================================================
        // Constructor/Destructor
        // ================================================================

        Logger();
        ~Logger();

        // ================================================================
        // Initialization Helpers
        // ================================================================

        void createLogFolder();
        void initiateMessages();
        void generateLogFilePath();

        // ================================================================
        // File Management
        // ================================================================

        void openLogFile();
        void closeLogFile();

        // ================================================================
        // Validation
        // ================================================================

        bool shouldDisplay(LogType type) const;
        bool isExisting(LogType type) const;

        // ================================================================
        // Message Formatting
        // ================================================================

        template <typename T>
        void replaceFirst(std::string &msg, const T &value) const {
        const size_t pos = msg.find("{}");
        if (pos != std::string::npos) {
            std::ostringstream oss;
            oss << value;
            msg.replace(pos, 2, oss.str());
        }
        }

        template <typename... Args>
        std::string formatMessage(std::string msg, Args &&...args) const {
            (replaceFirst(msg, std::forward<Args>(args)), ...);
            return msg;
        }

        // ================================================================
        // Member Variables
        // ================================================================
        std::unordered_map<LogType, std::string> _messages;
        std::unordered_set<LogLevel> _levelsToDisplay;
        std::ofstream _file;
        std::string _filePath;
        LogMode _mode;
};
} // namespace System
