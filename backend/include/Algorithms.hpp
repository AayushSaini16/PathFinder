#pragma once

#include "Graph.hpp"
#include "RouteResult.hpp"

namespace Algorithms {

    RouteResult bfs(
        const Graph& graph,
        NodeId source,
        NodeId destination
    );

    RouteResult dijkstra(
        const Graph& graph,
        NodeId source,
        NodeId destination
    );

    RouteResult aStar(
        const Graph& graph,
        NodeId source,
        NodeId destination
    );

}