#pragma once

#include "Graph.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct RouteResult {

    bool found = false;

    std::string algorithm;

    std::vector<NodeId> path;

    std::vector<std::int64_t> edgeIds;

    double totalDistance = 0.0;

    std::size_t nodesExplored = 0;

    double executionTimeMs = 0.0;
};