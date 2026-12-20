#include "Graph.hpp"
#include "Algorithms.hpp"
#include "DataLoader.hpp"
#include "GeoUtils.hpp"

#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>


void printResult(const RouteResult& result) {

    std::cout << "\n============================\n";

    std::cout << "Algorithm: "
              << result.algorithm << '\n';

    std::cout << "============================\n";

    if (!result.found) {

        std::cout << "No route found.\n";

        return;
    }

    std::cout << std::fixed
              << std::setprecision(3);

    std::cout << "Distance: "
              << result.totalDistance
              << " metres\n";

    std::cout << "Distance: "
              << result.totalDistance / 1000.0
              << " km\n";

    std::cout << "Road segments: "
              << result.path.size() - 1
              << '\n';

    std::cout << "Nodes explored: "
              << result.nodesExplored
              << '\n';

    std::cout << std::setprecision(6);

    std::cout << "Execution time: "
              << result.executionTimeMs
              << " ms\n";

    std::cout << "Path: ";

    for (std::size_t i = 0;
         i < result.path.size();
         i++) {

        std::cout << result.path[i];

        if (i + 1 < result.path.size()) {

            std::cout << " -> ";
        }
    }

    std::cout << '\n';
}


int main() {

    try {

        using Clock = std::chrono::steady_clock;

        std::cout << "==============================\n";
        std::cout << "       PathFinder v1.0\n";
        std::cout << "==============================\n";

        std::cout << "\nLoading Dwarka road network...\n";

        const auto start = Clock::now();

        Graph graph = DataLoader::loadGraph(
            "data/nodes.csv",
            "data/edges.csv"
        );

        const auto end = Clock::now();

        double loadingTime =
            std::chrono::duration<double, std::milli>(
                end - start
            ).count();

        std::cout << "\n===== NETWORK STATISTICS =====\n";

        std::cout << "Total nodes: "
                  << graph.getNodeCount()
                  << '\n';

        std::cout << "Total directed edges: "
                  << graph.getEdgeCount()
                  << '\n';

        std::cout << "Loading time: "
                  << loadingTime
                  << " ms\n";


        // Real OpenStreetMap junction IDs

        const NodeId source = 249824218;

        const NodeId destination = 249824242;


        std::cout << "\n===== ROUTE REQUEST =====\n";

        std::cout << "Source: "
                  << source << '\n';

        std::cout << "Destination: "
                  << destination << '\n';

        double directDistance =
            GeoUtils::haversine(
                graph.getNode(source),
                graph.getNode(destination)
            );

        std::cout << "Direct distance: "
                  << directDistance
                  << " metres\n";


        // Run all three algorithms

        RouteResult bfsResult =
            Algorithms::bfs(
                graph,
                source,
                destination
            );

        RouteResult dijkstraResult =
            Algorithms::dijkstra(
                graph,
                source,
                destination
            );

        RouteResult aStarResult =
            Algorithms::aStar(
                graph,
                source,
                destination
            );


        printResult(bfsResult);

        printResult(dijkstraResult);

        printResult(aStarResult);


        // Verify routing correctness

        std::cout << "\n===== VERIFICATION =====\n";

        if (!bfsResult.found ||
            !dijkstraResult.found ||
            !aStarResult.found) {

            throw std::runtime_error(
                "Expected a reachable destination"
            );
        }

        double difference = std::abs(
            dijkstraResult.totalDistance -
            aStarResult.totalDistance
        );

        if (difference > 1e-6) {

            throw std::runtime_error(
                "Dijkstra and A* distances differ"
            );
        }

        if (dijkstraResult.totalDistance >
            bfsResult.totalDistance + 1e-6) {

            throw std::runtime_error(
                "Dijkstra returned a longer route than BFS"
            );
        }

        std::cout
            << "Shortest distance verification: PASSED\n";


        // Compare explored nodes

        if (dijkstraResult.nodesExplored > 0) {

            double reduction =
                100.0 * (
                    1.0 -
                    static_cast<double>(
                        aStarResult.nodesExplored
                    ) /
                    dijkstraResult.nodesExplored
                );

            std::cout << std::fixed
                      << std::setprecision(2);

            std::cout
                << "A* node exploration reduction: "
                << reduction
                << "%\n";
        }

    } catch (const std::exception& error) {

        std::cerr << "\nError: "
                  << error.what()
                  << '\n';

        return 1;
    }

    return 0;
}