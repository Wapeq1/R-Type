cmake_minimum_required(VERSION 3.16)
project(LobbyClientLib)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Core Gui)
find_package(Threads REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(asio CONFIG REQUIRED)

# Sources principales
set(SOURCES
    LobbyClient.cpp
    ../../Network/ClientNetworkService/ClientNetworkService.cpp
    ../../Network/Serializer/Serializer.cpp
    ../../Log/Logger.cpp
)

file(GLOB_RECURSE GRAPHIC_SOURCES LobbyGraphic/src/*.cpp)
file(GLOB_RECURSE GRAPHIC_HEADERS LobbyGraphic/src/*.hpp)
set(HEADERS LobbyClient.hpp)
set(RESOURCES LobbyGraphic/resources.qrc)

# Crée une librairie statique
add_library(lobby_client STATIC
    ${SOURCES}
    ${HEADERS}
    ${GRAPHIC_SOURCES}
    ${GRAPHIC_HEADERS}
    ${RESOURCES}
)

target_include_directories(lobby_client PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/LobbyGraphic/src
    ../../ClientNetworkService
    ../../Serializer
)

target_link_libraries(lobby_client
    Qt6::Widgets
    Qt6::Core
    Qt6::Gui
    Threads::Threads
    asio::asio
)
