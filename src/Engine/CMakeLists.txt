set(ECS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/engine_core/ECS)

# Core ECS library (shared between client, server, and tools)
file(GLOB_RECURSE ECS_SOURCES CONFIGURE_DEPENDS
    ${ECS_DIR}/*.cpp
)
# Do not pull the benchmark mains into the engine library
list(FILTER ECS_SOURCES EXCLUDE REGEX "[/\\\\]benchmarks[/\\\\]")

add_library(rtype_ecs STATIC ${ECS_SOURCES})
target_include_directories(rtype_ecs PUBLIC
    ${ECS_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/engine_core
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(rtype_ecs PUBLIC
    SFML::Graphics
    SFML::Window
    SFML::System
)

option(RTYPE_BUILD_ECS_BENCHMARKS "Build standalone ECS benchmark executables" OFF)
if(RTYPE_BUILD_ECS_BENCHMARKS)
    file(GLOB BENCHMARK_SOURCES CONFIGURE_DEPENDS
        ${ECS_DIR}/benchmarks/*.cpp
    )
    foreach(bench_src ${BENCHMARK_SOURCES})
        get_filename_component(bench_name ${bench_src} NAME_WE)
        add_executable(ecs_${bench_name} ${bench_src})
        target_link_libraries(ecs_${bench_name} PRIVATE rtype_ecs)
        target_include_directories(ecs_${bench_name} PRIVATE ${ECS_DIR})
    endforeach()
endif()
