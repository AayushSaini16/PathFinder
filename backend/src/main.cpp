#include "Graph.hpp"
#include "Algorithms.hpp"

#include <iomanip>
#include <iostream>

#include "GeoUtils.hpp"
#include <cmath>

void printResult(const RouteResult& result) {

    std::cout << "\n===== ROUTE RESULT =====\n";

    std::cout << "Algorithm: "
              << result.algorithm << '\n';

    if (!result.found) {

        std::cout << "No route found.\n";

        return;
    }

    std::cout << "Path: ";

    for (std::size_t i = 0;
         i < result.path.size();
         i++) {

        std::cout << result.path[i];

        if (i + 1 < result.path.size()) {

            std::cout << " -> ";
        }
    }

    std::cout << "\nDistance: "
              << result.totalDistance
              << " metres\n";

    std::cout << "Number of edges: "
              << result.path.size() - 1
              << '\n';

    std::cout << "Nodes explored: "
              << result.nodesExplored
              << '\n';

    std::cout << std::fixed
              << std::setprecision(6);

    std::cout << "Execution time: "
              << result.executionTimeMs
              << " ms\n";

    std::cout << std::defaultfloat;
}

int main() {

    std::cout << "==============================\n";
    std::cout << "       PathFinder v1.0\n";
    std::cout << "==============================\n";

    Graph graph;

    // Create junctions

    graph.addNode(1, 28.6090, 77.0340);
    graph.addNode(2, 28.6100, 77.0360);
    graph.addNode(3, 28.6110, 77.0370);
    graph.addNode(4, 28.6120, 77.0390);
    graph.addNode(5, 28.6140, 77.0410);

    // Create roads

    graph.addEdge(1, 2, 400);
    graph.addEdge(1, 3, 700);
    graph.addEdge(2, 3, 200);
    graph.addEdge(2, 4, 600);
    graph.addEdge(3, 4, 300);
    graph.addEdge(4, 5, 500);

    graph.printGraph();

        // Test 1: Compare BFS and Dijkstra

    std::cout << "\nTEST 1: Algorithm Comparison\n";

    RouteResult bfsResult =
        Algorithms::bfs(graph, 1, 5);

    RouteResult dijkstraResult =
        Algorithms::dijkstra(graph, 1, 5);

    printResult(bfsResult);

    printResult(dijkstraResult);

        // Execute A* algorithm

    RouteResult aStarResult =
        Algorithms::aStar(graph, 1, 5);

    printResult(aStarResult);

    // Calculate direct geographical distance

    double directDistance =
        GeoUtils::haversine(
            graph.getNode(1),
            graph.getNode(5)
        );

    std::cout << "\nDirect geographical distance: "
              << directDistance
              << " metres\n";

    // Verify shortest path consistency

    if (dijkstraResult.found &&
        aStarResult.found) {

        double difference = std::abs(
            dijkstraResult.totalDistance -
            aStarResult.totalDistance
        );

        if (difference < 1e-6) {

            std::cout
                << "Shortest path verification: PASSED\n";

        } else {

            std::cout
                << "Shortest path verification: FAILED\n";

            return 1;
        }

    } else {

        std::cout
            << "Expected route was not found.\n";

        return 1;
    }

    // Compare route distances

    if (bfsResult.found &&
        dijkstraResult.found) {

        double savedDistance =
            bfsResult.totalDistance -
            dijkstraResult.totalDistance;

        std::cout << "\nDistance saved: "
                  << savedDistance
                  << " metres\n";

        if (bfsResult.totalDistance > 0) {

            double improvement =
                (savedDistance /
                 bfsResult.totalDistance) * 100.0;

            std::cout << std::fixed
                      << std::setprecision(2);

            std::cout << "Distance reduction: "
                      << improvement
                      << "%\n";

            std::cout << std::defaultfloat
                      << std::setprecision(6);
        }
    }

    // Test 2: Unreachable destination

    std::cout << "\nTEST 2: Unreachable Route\n";

    printResult(
        Algorithms::dijkstra(graph, 5, 1)
    );

    // Test 3: Same location

    std::cout << "\nTEST 3: Same Location\n";

    printResult(
        Algorithms::dijkstra(graph, 2, 2)
    );

    // Test 4: Invalid destination

    std::cout << "\nTEST 4: Invalid Node\n";

    printResult(
        Algorithms::dijkstra(graph, 1, 99)
    );

        // A* edge case tests

    std::cout << "\nTEST 5: A* Unreachable Route\n";

    printResult(
        Algorithms::aStar(graph, 5, 1)
    );

    std::cout << "\nTEST 6: A* Same Location\n";

    printResult(
        Algorithms::aStar(graph, 2, 2)
    );

    std::cout << "\nTEST 7: A* Invalid Node\n";

    printResult(
        Algorithms::aStar(graph, 1, 99)
    );

    return 0;
}