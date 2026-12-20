#include "httplib.h"
#include "json.hpp"

#include "Graph.hpp"
#include "DataLoader.hpp"

#include <chrono>
#include <exception>
#include <iostream>
#include <string>

using json = nlohmann::json;


// Send JSON response

void sendJson(
    httplib::Response& response,
    const json& data,
    int statusCode = 200
) {

    response.status = statusCode;

    response.set_content(
        data.dump(),
        "application/json"
    );
}


int main() {

    try {

        std::cout
            << "================================\n"
            << "       PathFinder API v1.0\n"
            << "================================\n";

        std::cout
            << "\nLoading Dwarka road network...\n";

        using Clock = std::chrono::steady_clock;

        const auto start = Clock::now();

        // Load graph once during server startup

        const Graph graph = DataLoader::loadGraph(
            "data/nodes.csv",
            "data/edges.csv"
        );

        const auto end = Clock::now();

        const double loadingTime =
            std::chrono::duration<double, std::milli>(
                end - start
            ).count();

        const auto nodeCount =
            graph.getNodeCount();

        const auto edgeCount =
            graph.getEdgeCount();

        std::cout << "Nodes: "
                  << nodeCount << '\n';

        std::cout << "Directed edges: "
                  << edgeCount << '\n';

        std::cout << "Loading time: "
                  << loadingTime << " ms\n";


        // Initialize HTTP server

        httplib::Server server;


        // Root endpoint

        server.Get(
            "/",
            [](const httplib::Request&,
               httplib::Response& response) {

                json data = {

                    {"name", "PathFinder API"},

                    {"version", "1.0.0"},

                    {"status", "running"},

                    {"description",
                     "C++ geographic routing engine"},

                    {"endpoints", {
                        "/health",
                        "/api/v1/stats"
                    }}
                };

                sendJson(response, data);
            }
        );


        // Health check endpoint

        server.Get(
            "/health",
            [](const httplib::Request&,
               httplib::Response& response) {

                json data = {

                    {"status", "healthy"},

                    {"service", "PathFinder"},

                    {"graph_loaded", true}
                };

                sendJson(response, data);
            }
        );


        // Network statistics endpoint

        server.Get(
            "/api/v1/stats",

            [nodeCount, edgeCount, loadingTime](
                const httplib::Request&,
                httplib::Response& response
            ) {

                json data = {

                    {"region", "Dwarka, Delhi"},

                    {"total_nodes", nodeCount},

                    {"total_directed_edges", edgeCount},

                    {"graph_loading_time_ms",
                     loadingTime},

                    {"graph_type",
                     "Weighted Directed Multigraph"},

                    {"algorithms", {
                        "BFS",
                        "Dijkstra",
                        "A*"
                    }},

                    {"data_source", "OpenStreetMap"}
                };

                sendJson(response, data);
            }
        );


        // Handle unknown endpoints

        server.set_error_handler(
            [](const httplib::Request&,
               httplib::Response& response) {

                if (response.status == 404 &&
                    response.body.empty()) {

                    json error = {

                        {"error", "Endpoint not found"},

                        {"status", 404}
                    };

                    sendJson(response, error, 404);
                }
            }
        );


        // Start server

        std::cout
            << "\nServer listening on "
            << "http://127.0.0.1:8080\n";

        std::cout
            << "Press CTRL+C to stop the server.\n";

        if (!server.listen("127.0.0.1", 8080)) {

            std::cerr
                << "Failed to start HTTP server.\n";

            return 1;
        }

    } catch (const std::exception& error) {

        std::cerr << "Server error: "
                  << error.what()
                  << '\n';

        return 1;
    }

    return 0;
}