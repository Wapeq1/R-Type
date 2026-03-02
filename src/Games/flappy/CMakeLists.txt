cmake_minimum_required(VERSION 3.16)

set(FLAPPY_ECS_OFFLINE_SOURCES
    main.cpp
    FlappyGame.cpp
)

add_executable(flappy_ecs_offline
    ${FLAPPY_ECS_OFFLINE_SOURCES}
)

target_link_libraries(flappy_ecs_offline PRIVATE
    rtype_ecs
    SFML::Graphics
    SFML::Window
    SFML::System
)
