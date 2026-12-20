#include "Algorithms.hpp"
#include "DataLoader.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>


constexpr int QUERY_COUNT = 500;

constexpr unsigned int RANDOM_SEED = 42;


// Stores benchmark measurements

struct BenchmarkStats {

    std::string name;

    std::vector<double> executionTimes;

    double totalDistance = 0.0;

    std::size_t totalNodes = 0;

    explicit BenchmarkStats(std::string algorithm)
        : name(std::move(algorithm)) {}

    void add(const RouteResult& result) {

        executionTimes.push_back(
            result.executionTimeMs
        );

        totalDistance += result.totalDistance;

        totalNodes += result.nodesExplored;
    }

    double averageTime() const {

        if (executionTimes.empty()) {
            return 0.0;
        }

        return std::accumulate(
            executionTimes.begin(),
            executionTimes.end(),
            0.0
        ) / executionTimes.size();
    }

    double averageNodes() const {

        if (executionTimes.empty()) {
            return 0.0;
        }

        return static_cast<double>(totalNodes)
             / executionTimes.size();
    }

    double averageDistance() const {

        if (executionTimes.empty()) {
            return 0.0;
        }

        return totalDistance
             / executionTimes.size();
    }

    double percentile(double p) const {

        if (executionTimes.empty()) {
            return 0.0;
        }

        auto sorted = executionTimes;

        std::sort(
            sorted.begin(),
            sorted.end()
        );

        std::size_t index =
            static_cast<std::size_t>(
                std::ceil(p * sorted.size())
            ) - 1;

        return sorted.at(index);
    }
};


// Display individual algorithm statistics

void printStats(const BenchmarkStats& stats) {

    std::cout << "\n================================\n";

    std::cout << "Algorithm: "
              << stats.name << '\n';

    std::cout << "================================\n";

    std::cout << std::fixed
              << std::setprecision(6);

    std::cout << "Average execution time: "
              << stats.averageTime()
              << " ms\n";

    std::cout << "Median execution time: "
              << stats.percentile(0.50)
              << " ms\n";

    std::cout << "P95 execution time: "
              << stats.percentile(0.95)
              << " ms\n";

    std::cout << "P99 execution time: "
              << stats.percentile(0.99)
              << " ms\n";

    std::cout << std::setprecision(2);

    std::cout << "Average nodes explored: "
              << stats.averageNodes()
              << '\n';

    std::cout << "Average distance: "
              << stats.averageDistance() / 1000.0
              << " km\n";
}


int main() {

    try {

        std::cout
            << "Loading Dwarka road network...\n";

        Graph graph = DataLoader::loadGraph(
            "data/nodes.csv",
            "data/edges.csv"
        );

        auto nodeIds = graph.getAllNodeIds();

        // Stable ordering for reproducibility

        std::sort(
            nodeIds.begin(),
            nodeIds.end()
        );

        if (nodeIds.size() < 2) {

            throw std::runtime_error(
                "Insufficient nodes"
            );
        }

        std::cout << "Nodes: "
                  << graph.getNodeCount()
                  << '\n';

        std::cout << "Directed edges: "
                  << graph.getEdgeCount()
                  << '\n';

        // Random number generator

        std::mt19937 generator(RANDOM_SEED);

        std::uniform_int_distribution<std::size_t>
            distribution(0, nodeIds.size() - 1);

        BenchmarkStats bfsStats("BFS");

        BenchmarkStats dijkstraStats("Dijkstra");

        BenchmarkStats aStarStats("A*");

        int reachable = 0;

        int unreachable = 0;

        int distanceMatches = 0;

        int bfsOptimal = 0;

        std::set<std::pair<NodeId, NodeId>>
            selectedPairs;

        std::filesystem::create_directories(
            "benchmarks"
        );

        std::ofstream output(
            "benchmarks/results.csv"
        );

        if (!output.is_open()) {

            throw std::runtime_error(
                "Cannot create benchmark report"
            );
        }

        output << std::setprecision(15);

        output
            << "source,destination,reachable,"
            << "bfs_distance,dijkstra_distance,"
            << "astar_distance,"
            << "bfs_time,dijkstra_time,astar_time,"
            << "bfs_nodes,dijkstra_nodes,astar_nodes\n";

        std::cout
            << "\nStarting benchmark...\n";

        // Warm-up runs

        for (int i = 0; i < 5; i++) {

            NodeId source =
                nodeIds[distribution(generator)];

            NodeId destination =
                nodeIds[distribution(generator)];

            Algorithms::bfs(
                graph, source, destination
            );

            Algorithms::dijkstra(
                graph, source, destination
            );

            Algorithms::aStar(
                graph, source, destination
            );
        }

        // Generate distinct source-destination pairs

        if (nodeIds.size() *
            (nodeIds.size() - 1) < QUERY_COUNT) {

            throw std::runtime_error(
                "Insufficient unique routing pairs"
            );
        }

        while (selectedPairs.size() < QUERY_COUNT) {

            NodeId source =
                nodeIds[distribution(generator)];

            NodeId destination =
                nodeIds[distribution(generator)];

            if (source == destination) {
                continue;
            }

            selectedPairs.emplace(
                source,
                destination
            );
        }

        int completed = 0;

        for (const auto& [source, destination]
             : selectedPairs) {

            std::array<RouteResult, 3> results;

            // Rotate execution order to reduce bias

            for (int j = 0; j < 3; j++) {

                int algorithm =
                    (completed + j) % 3;

                if (algorithm == 0) {

                    results[0] =
                        Algorithms::bfs(
                            graph,
                            source,
                            destination
                        );

                } else if (algorithm == 1) {

                    results[1] =
                        Algorithms::dijkstra(
                            graph,
                            source,
                            destination
                        );

                } else {

                    results[2] =
                        Algorithms::aStar(
                            graph,
                            source,
                            destination
                        );
                }
            }

            const auto& bfs = results[0];

            const auto& dijkstra = results[1];

            const auto& astar = results[2];

            // Verify reachability agreement

            if (bfs.found != dijkstra.found ||
                astar.found != dijkstra.found) {

                throw std::runtime_error(
                    "Reachability mismatch for " +
                    std::to_string(source) +
                    " -> " +
                    std::to_string(destination)
                );
            }

            output << source << ','
                   << destination << ','
                   << dijkstra.found << ',';

            if (dijkstra.found) {

                reachable++;

                bfsStats.add(bfs);

                dijkstraStats.add(dijkstra);

                aStarStats.add(astar);

                double difference = std::abs(
                    dijkstra.totalDistance -
                    astar.totalDistance
                );

                if (difference <= 1e-6) {

                    distanceMatches++;
                }

                if (std::abs(
                        bfs.totalDistance -
                        dijkstra.totalDistance
                    ) <= 1e-6) {

                    bfsOptimal++;
                }

                if (bfs.totalDistance + 1e-6 <
                    dijkstra.totalDistance) {

                    throw std::runtime_error(
                        "BFS returned a shorter distance "
                        "than Dijkstra"
                    );
                }

                output << bfs.totalDistance << ','
                       << dijkstra.totalDistance << ','
                       << astar.totalDistance << ',';

            } else {

                unreachable++;

                output << ",,,";
            }

            output << bfs.executionTimeMs << ','
                   << dijkstra.executionTimeMs << ','
                   << astar.executionTimeMs << ','
                   << bfs.nodesExplored << ','
                   << dijkstra.nodesExplored << ','
                   << astar.nodesExplored << '\n';

            completed++;

            if (completed % 50 == 0) {

                std::cout << "Completed "
                          << completed
                          << "/"
                          << QUERY_COUNT
                          << " queries\n";
            }
        }

        output.close();

        if (!output) {

            throw std::runtime_error(
                "Failed to save benchmark report"
            );
        }

        if (reachable == 0) {

            throw std::runtime_error(
                "No reachable routes found"
            );
        }

        std::cout
            << "\n===== BENCHMARK SUMMARY =====\n";

        std::cout << "Total queries: "
                  << QUERY_COUNT << '\n';

        std::cout << "Reachable routes: "
                  << reachable << '\n';

        std::cout << "Unreachable routes: "
                  << unreachable << '\n';

        std::cout
            << "Statistics below cover reachable routes.\n";

        printStats(bfsStats);

        printStats(dijkstraStats);

        printStats(aStarStats);

        std::cout
            << "\n===== A* VS DIJKSTRA =====\n";

        double nodeReduction =
            100.0 * (
                1.0 -
                aStarStats.averageNodes() /
                dijkstraStats.averageNodes()
            );

        std::cout << std::fixed
                  << std::setprecision(2);

        std::cout << "Node exploration reduction: "
                  << nodeReduction << "%\n";

        if (dijkstraStats.averageTime() > 0 &&
            aStarStats.averageTime() > 0) {

            double timeReduction =
                100.0 * (
                    1.0 -
                    aStarStats.averageTime() /
                    dijkstraStats.averageTime()
                );

            double speedup =
                dijkstraStats.averageTime() /
                aStarStats.averageTime();

            std::cout << "Execution time reduction: "
                      << timeReduction << "%\n";

            std::cout << "Speedup: "
                      << speedup << "x\n";
        }

        std::cout << "Distance agreement: "
                  << 100.0 * distanceMatches / reachable
                  << "%\n";

        std::cout
            << "\n===== BFS VS DIJKSTRA =====\n";

        std::cout << "BFS shortest-distance matches: "
                  << 100.0 * bfsOptimal / reachable
                  << "%\n";

        double extraDistance =
            100.0 * (
                bfsStats.averageDistance() /
                dijkstraStats.averageDistance()
                - 1.0
            );

        std::cout << "BFS aggregate extra distance: "
                  << extraDistance << "%\n";

        std::cout
            << "\nReport saved to benchmarks/results.csv\n";

        if (distanceMatches != reachable) {

            throw std::runtime_error(
                "A* shortest-distance verification failed"
            );
        }

        std::cout
            << "All distance checks passed.\n";

    } catch (const std::exception& error) {

        std::cerr << "Error: "
                  << error.what()
                  << '\n';

        return 1;
    }

    return 0;
}