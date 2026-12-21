#include "Algorithms.hpp"

#include <algorithm>
#include <chrono>
#include <functional>
#include <queue>
#include <unordered_map>
#include <utility>
#include <vector>

RouteResult Algorithms::dijkstra(
    const Graph& graph,
    NodeId source,
    NodeId destination
) {

    using Clock = std::chrono::steady_clock;

    const auto startTime = Clock::now();

    RouteResult result;

    result.algorithm = "Dijkstra";

    // Record execution time

    auto finish = [&]() {

        result.executionTimeMs =
            std::chrono::duration<double, std::milli>(
                Clock::now() - startTime
            ).count();
    };

    // Validate input nodes

    if (!graph.hasNode(source) ||
        !graph.hasNode(destination)) {

        finish();

        return result;
    }

    // Pair stores {distance, nodeId}

    using State = std::pair<double, NodeId>;

    // Min-heap

    std::priority_queue<
        State,
        std::vector<State>,
        std::greater<State>
    > minHeap;

    // Shortest known distances

    std::unordered_map<NodeId, double> distance;

    // Parent map for route reconstruction

    std::unordered_map<NodeId, NodeId> parent;

    std::unordered_map<NodeId, std::int64_t> parentEdge;

    // Initialize source

    distance[source] = 0.0;

    minHeap.emplace(0.0, source);

    // Dijkstra traversal

    while (!minHeap.empty()) {

        auto [currentDistance, current] =
            minHeap.top();

        minHeap.pop();

        // Skip outdated heap entries

        if (currentDistance > distance.at(current)) {
            continue;
        }

        result.nodesExplored++;

        // Destination reached

        if (current == destination) {

            result.found = true;

            result.totalDistance = currentDistance;

            break;
        }

        // Explore outgoing roads

        for (const auto& edge :
             graph.getNeighbors(current)) {

            NodeId neighbor = edge.destination;

            double newDistance =
                currentDistance + edge.distance;

            auto it = distance.find(neighbor);

            // Edge relaxation

            if (it == distance.end() ||
                newDistance < it->second) {

                distance[neighbor] = newDistance;

                parent[neighbor] = current;

                parentEdge[neighbor] = edge.edgeId;

                minHeap.emplace(
                    newDistance,
                    neighbor
                );
            }
        }
    }

    // Path reconstruction

    if (result.found) {

        NodeId current = destination;

        while (current != source) {

            result.path.push_back(current);

            result.edgeIds.push_back(
    parentEdge.at(current)
);

            current = parent.at(current);
        }

        result.path.push_back(source);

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