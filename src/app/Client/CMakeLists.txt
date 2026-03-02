# src/app/Client/CMakeLists.txt

# --- AJOUT 1 : Configuration indispensable pour Qt ---
# Active la compilation automatique des MOC (Meta-Object Compiler), des ressources et des UI
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Trouve les paquets Qt installés par vcpkg
find_package(Qt6 REQUIRED COMPONENTS Widgets Core Gui Network)
# -----------------------------------------------------

file(GLOB_RECURSE CLIENT_SOURCES
    Core/*.cpp
    Graphic/*.cpp
    Utils/*.cpp
    Utils/*/*.cpp
    main.cpp
    ../../Engine/engine_network/ClientNetworkService/*.cpp
    ../../Engine/engine_network/Serializer/*.cpp
)

list(APPEND CLIENT_SOURCES
    ${CMAKE_SOURCE_DIR}/src/Games/rtype/ClientInstance/RtypeClientGame.cpp
    ${CMAKE_SOURCE_DIR}/src/Games/flappy/ClientInstance/FlappyClientGame.cpp
)

file(GLOB_RECURSE TOOLS_SOURCES
    ${CMAKE_SOURCE_DIR}/src/Tools/*.cpp
)

# Exclude Qt-based lobby client sources (built as a separate target) from the generic client binary
list(FILTER TOOLS_SOURCES EXCLUDE REGEX "/Lobby/LobbyClient/")

list(FILTER TOOLS_SOURCES EXCLUDE REGEX "Network/Lobby/Utils")

set(LOBBY_RESOURCES 
    ${CMAKE_SOURCE_DIR}/src/Tools/Lobby/LobbyClient/LobbyGraphic/resources.qrc
)

add_executable(rtype_client
    ${CLIENT_SOURCES}
    ${TOOLS_SOURCES}
    ${LOBBY_RESOURCES}
)

target_include_directories(rtype_client PUBLIC
    ${CMAKE_SOURCE_DIR}/src/app/Client
    ${CMAKE_SOURCE_DIR}/src/app/Client/Utils
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/Tools
)

target_link_libraries(rtype_client
    SFML::Graphics
    SFML::Window
    SFML::Audio
    SFML::Network
    SFML::System
    asio::asio
    rtype_ecs
    Qt6::Widgets
    Qt6::Core
    Qt6::Gui
    Qt6::Network
    lobby_client
)

# macOS bundle uniquement
if(APPLE)
    set_target_properties(rtype_client PROPERTIES MACOSX_BUNDLE TRUE)
endif()
