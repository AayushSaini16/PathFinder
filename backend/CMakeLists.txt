cmake_minimum_required(VERSION 3.20)

project(PathFinder VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


# Shared routing engine

add_library(routing_engine STATIC
    src/Graph.cpp
    src/BFS.cpp
    src/Dijkstra.cpp
    src/AStar.cpp
    src/GeoUtils.cpp
    src/DataLoader.cpp
)

target_include_directories(
    routing_engine PUBLIC include
)

target_compile_options(
    routing_engine PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)


# Main application

add_executable(
    pathfinder
    src/main.cpp
)

target_link_libraries(
    pathfinder PRIVATE routing_engine
)


# Benchmark application

add_executable(
    benchmark
    src/Benchmark.cpp
)

target_link_libraries(
    benchmark PRIVATE routing_engine
)


foreach(target pathfinder benchmark)

    target_compile_options(
        ${target} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

endforeach()