#pragma once

#include "Graph.hpp"
#include "RouteResult.hpp"

namespace Algorithms {

    RouteResult bfs(
        const Graph& graph,
        NodeId source,
        NodeId destination
    );

}