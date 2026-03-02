/*
** EPITECH PROJECT, 2025
** G-CPP-500-MAR-5-2-rtype-3
** File description:
** Lobby
*/

#include "Lobby.hpp"
#include "../ui/windows/MainWindow.hpp"
#include "../controllers/LobbyController.hpp"

Lobby::Lobby()
    : argc(initArgc()),
      argv(initArgv()),
      app(argc, argv),
      window(nullptr),
      controller(nullptr)
{
    controller = new LobbyController();
    window = new MainWindow(controller);
}

Lobby::~Lobby() {
    delete window;
    delete controller;
}

void Lobby::run() {
    window->show();
    app.exec();
}

int Lobby::initArgc() {
    return 1;
}

char **Lobby::initArgv() {
    static char arg0[] = "appname";
    static char *argv[] = { arg0, nullptr };
    return argv;
}

std::vector<std::string> Lobby::getCommand() {
    return controller->getCommand();
}

std::string Lobby::getUsername() const {
    return _username;
}

void Lobby::setClient(LobbyClient *client) {
    if (controller) {
        controller->setClient(client);
    }
}
