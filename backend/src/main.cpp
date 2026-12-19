#include <iostream>

#include "Graph.hpp"

int main() {

    std::cout << "==============================\n";
    std::cout << "       PathFinder v1.0\n";
    std::cout << "==============================\n";

    Graph graph;

    // Create five sample junctions

    graph.addNode(1, 28.6090, 77.0340);
    graph.addNode(2, 28.6100, 77.0360);
    graph.addNode(3, 28.6120, 77.0380);
    graph.addNode(4, 28.6130, 77.0400);
    graph.addNode(5, 28.6150, 77.0420);

    // Create sample roads

    graph.addEdge(1, 2, 400);
    graph.addEdge(1, 3, 700);
    graph.addEdge(2, 3, 200);
    graph.addEdge(2, 4, 600);
    graph.addEdge(3, 4, 300);
    graph.addEdge(4, 5, 500);

    // Display graph

    graph.printGraph();

    // Test duplicate node rejection

    bool duplicate = graph.addNode(
        1, 28.6090, 77.0340
    );

    std::cout << "\nDuplicate node accepted: "
              << std::boolalpha
              << duplicate
              << '\n';

    // Test invalid road rejection

    bool invalidRoad = graph.addEdge(
        1, 99, 500
    );

    std::cout << "Invalid road accepted: "
              << invalidRoad
              << '\n';

    return 0;
}