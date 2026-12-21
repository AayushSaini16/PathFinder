#include "Algorithms.hpp"
#include "GeoUtils.hpp"

#include <algorithm>
#include <chrono>
#include <functional>
#include <queue>
#include <tuple>
#include <unordered_map>
#include <vector>

RouteResult Algorithms::aStar(
    const Graph& graph,
    NodeId source,
    NodeId destination
) {

    using Clock = std::chrono::steady_clock;

    const auto startTime = Clock::now();

    RouteResult result;

    result.algorithm = "A*";

    auto finish = [&]() {

        result.executionTimeMs =
            std::chrono::duration<double, std::milli>(
                Clock::now() - startTime
            ).count();
    };

    // Validate source and destination

    if (!graph.hasNode(source) ||
        !graph.hasNode(destination)) {

        finish();

        return result;
    }

    const Node& target =
        graph.getNode(destination);

    // Calculate estimated remaining distance

    auto heuristic = [&](NodeId id) {

        return GeoUtils::haversine(
            graph.getNode(id),
            target
        );
    };

    // State stores {f-score, g-score, node ID}

    using State =
        std::tuple<double, double, NodeId>;

    std::priority_queue<
        State,
        std::vector<State>,
        std::greater<State>
    > minHeap;

    // Actual shortest known distances

    std::unordered_map<NodeId, double> gScore;

    // Parent information

    std::unordered_map<NodeId, NodeId> parent;

    std::unordered_map<NodeId, std::int64_t> parentEdge;

    gScore[source] = 0.0;

    minHeap.emplace(
        heuristic(source),
        0.0,
        source
    );

    // A* traversal

    while (!minHeap.empty()) {

        const auto state = minHeap.top();

        minHeap.pop();

        const double currentG =
            std::get<1>(state);

        const NodeId current =
            std::get<2>(state);

        // Skip outdated entries

        if (currentG > gScore.at(current)) {

            continue;
        }

        result.nodesExplored++;

        // Destination reached

        if (current == destination) {

            result.found = true;

            result.totalDistance = currentG;

            break;
        }

        // Explore outgoing roads

        for (const auto& edge :
             graph.getNeighbors(current)) {

            const NodeId neighbor =
                edge.destination;

            const double tentativeG =
                currentG + edge.distance;

            auto it = gScore.find(neighbor);

            // Edge relaxation

            if (it == gScore.end() ||
                tentativeG < it->second) {

                gScore[neighbor] = tentativeG;

                parent[neighbor] = current;

                parentEdge[neighbor] = edge.edgeId;

                const double fScore =
                    tentativeG + heuristic(neighbor);

                minHeap.emplace(
                    fScore,
                    tentativeG,
                    neighbor
                );
            }
        }
    }

    // Reconstruct shortest route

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