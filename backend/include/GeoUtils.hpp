#pragma once

#include "Graph.hpp"

namespace GeoUtils {

    double toRadians(double degrees);

    double haversine(
        const Node& first,
        const Node& second
    );

    struct NearestNodeResult {

        NodeId nodeId;

        double distance;
    };

    NearestNodeResult findNearestNode(
        const Graph& graph,
        double latitude,
        double longitude
    );

}