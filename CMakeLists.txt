# ./CMakeLists.txt

cmake_minimum_required(VERSION 3.16)
project(rtype LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (WIN32)
    add_definitions(-D_WIN32_WINNT=0x0A00)
endif()

find_package(SFML CONFIG REQUIRED COMPONENTS Graphics Window Audio Network System)
find_package(asio CONFIG REQUIRED)
find_package(Qt6 CONFIG REQUIRED COMPONENTS Widgets)

add_subdirectory(src/Engine)
add_subdirectory(src/app/Client)
add_subdirectory(src/app/Server)
add_subdirectory(src/Tools/Lobby/LobbyClient)
add_subdirectory(src/Games/rtype)
add_subdirectory(src/Games/flappy)
