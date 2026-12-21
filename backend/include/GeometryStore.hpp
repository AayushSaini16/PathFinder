#pragma once

#include "Graph.hpp"
#include "RouteResult.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>


struct Coordinate {

    double latitude;

    double longitude;
};


class GeometryStore {

private:

    std::unordered_map<
        std::int64_t,
        std::vector<Coordinate>
    > geometries;

    std::size_t totalPoints = 0;


public:

    void load(const std::string& filePath);

    std::vector<Coordinate> getRouteGeometry(
        const RouteResult& route,
        const Graph& graph
    ) const;

    std::size_t getEdgeCount() const;

    std::size_t getPointCount() const;
};