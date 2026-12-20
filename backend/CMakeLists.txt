cmake_minimum_required(VERSION 3.20)

project(PathFinder VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(pathfinder
    src/main.cpp
    src/Graph.cpp
    src/BFS.cpp
    src/Dijkstra.cpp
    src/AStar.cpp
    src/GeoUtils.cpp
    src/DataLoader.cpp
)

target_include_directories(pathfinder PRIVATE include)

target_compile_options(pathfinder PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)