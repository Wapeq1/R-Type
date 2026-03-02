/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** Lobby
*/

#pragma once

#include <QApplication>

// Forward declarations
class MainWindow;
class LobbyClient;
class LobbyController;

class Lobby {
    public:
        Lobby();
        ~Lobby();

        void run();
        std::vector<std::string> getCommand();

        std::string getUsername() const;

        void setClient(LobbyClient *client);

    private:
        std::vector<std::string> _commands;
        int argc;
        char **argv;
        QApplication app;
        MainWindow *window;
        LobbyController *controller;

        std::string _username;

        static int initArgc();
        static char **initArgv();
};
