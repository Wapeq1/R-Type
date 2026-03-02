cmake_minimum_required(VERSION 3.16)

set(RTYPE_ECS_OFFLINE_SOURCES
    main.cpp
)

add_executable(rtype_ecs_offline
    ${RTYPE_ECS_OFFLINE_SOURCES}
)

target_link_libraries(rtype_ecs_offline PRIVATE
    rtype_ecs
    SFML::Graphics
    SFML::Window
    SFML::System
)
