file(GLOB_RECURSE SERVER_SOURCES
    Core/*.cpp
    Game/*.cpp
    Libso/*.cpp
    Network/*.cpp
    Utils/*.cpp
    Utils/*/*.cpp
    main.cpp
)

list(APPEND SERVER_SOURCES
    ${CMAKE_SOURCE_DIR}/src/Games/rtype/ServerInstance/RtypeServerGame.cpp
    ${CMAKE_SOURCE_DIR}/src/Games/flappy/ServerInstance/FlappyServerGame.cpp
)

file(GLOB_RECURSE GAMES_SERVER_SYSTEMS
    ${CMAKE_SOURCE_DIR}/src/Games/rtype/ServerInstance/Systems/*.cpp
    ${CMAKE_SOURCE_DIR}/src/Games/flappy/ServerInstance/Systems/*.cpp
)

list(APPEND SERVER_SOURCES
    ${GAMES_SERVER_SYSTEMS}
)

file(GLOB_RECURSE TOOLS_SOURCES
    ${CMAKE_SOURCE_DIR}/src/Tools/*.cpp
)

list(FILTER TOOLS_SOURCES EXCLUDE REGEX "LobbyClient")
list(FILTER TOOLS_SOURCES EXCLUDE REGEX "ClientNetworkService")
list(FILTER TOOLS_SOURCES EXCLUDE REGEX "Lobby/Utils")

add_executable(rtype_server
    ${SERVER_SOURCES}
    ${TOOLS_SOURCES}
)

target_include_directories(rtype_server PUBLIC
    ${CMAKE_SOURCE_DIR}/src/app/Server
    ${CMAKE_SOURCE_DIR}/src/app/Server/Utils
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/Tools
    ${CMAKE_SOURCE_DIR}/src/Games/rtype
    ${CMAKE_SOURCE_DIR}/src/Games/flappy
)

target_link_libraries(rtype_server
    SFML::Network
    SFML::System
    asio::asio
    rtype_ecs
    lobby_client
)
