#include "Algorithms.hpp"

#include <algorithm>
#include <chrono>
#include <queue>
#include <unordered_map>
#include <unordered_set>

RouteResult Algorithms::bfs(
    const Graph& graph,
    NodeId source,
    NodeId destination
) {

    using Clock = std::chrono::steady_clock;

    const auto startTime = Clock::now();

    RouteResult result;

    result.algorithm = "BFS";

    // Record execution time before returning

    auto finish = [&]() {

        const auto endTime = Clock::now();

        result.executionTimeMs =
            std::chrono::duration<double, std::milli>(
                endTime - startTime
            ).count();
    };

    // Validate source and destination

    if (!graph.hasNode(source) ||
        !graph.hasNode(destination)) {

        finish();
        return result;
    }

    // BFS data structures

    std::queue<NodeId> pending;

    std::unordered_set<NodeId> visited;

    std::unordered_map<NodeId, NodeId> parent;

    std::unordered_map<NodeId, std::int64_t> parentEdge;

    std::unordered_map<NodeId, double> edgeDistance;

    // Initialize source

    pending.push(source);

    visited.insert(source);

    // BFS traversal

    while (!pending.empty()) {

        NodeId current = pending.front();

        pending.pop();

        result.nodesExplored++;

        // Destination reached

        if (current == destination) {

            result.found = true;

            break;
        }

        // Explore neighbouring junctions

        for (const auto& edge :
             graph.getNeighbors(current)) {

            NodeId neighbor = edge.destination;

            // Skip already visited nodes

            if (visited.find(neighbor)
                != visited.end()) {

                continue;
            }

            // Mark node as visited

            visited.insert(neighbor);

            // Store parent for path reconstruction

            parent[neighbor] = current;

            parentEdge[neighbor] = edge.edgeId;

            // Store selected road distance

            edgeDistance[neighbor] = edge.distance;

            // Add node to queue

            pending.push(neighbor);
        }
    }

    // Reconstruct the route

    if (result.found) {

        NodeId current = destination;

        while (current != source) {

            result.path.push_back(current);

            result.edgeIds.push_back(
    parentEdge.at(current)
);

            result.totalDistance +=
                edgeDistance.at(current);

            current = parent.at(current);
        }

        result.path.push_back(source);

        // Convert destination-to-source order
        // into source-to-destination order

        std::reverse(
            result.path.begin(),
            result.path.end()
        );

        std::reverse(
    result.edgeIds.begin(),
    result.edgeIds.end()
);
    }

    finish();

    return result;
}