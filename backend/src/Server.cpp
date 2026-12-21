#include "httplib.h"
#include "json.hpp"

#include "Graph.hpp"
#include "DataLoader.hpp"

#include <chrono>
#include <exception>
#include <iostream>
#include <string>

#include "Algorithms.hpp"
#include "GeoUtils.hpp"

#include <cmath>
#include <limits>

#include "GeometryStore.hpp"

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

// Convert routing results into JSON

json buildRouteResponse(
    const RouteResult& result,
    const Graph& graph,
    const GeometryStore& geometryStore
) {

    json data = {

        {"algorithm", result.algorithm},

        {"found", result.found},

        {"nodes_explored", result.nodesExplored},

        {"execution_time_ms", result.executionTimeMs}
    };

    if (!result.found) {

        data["message"] = "No route available";

        return data;
    }

    // Obtain actual geographical road geometry

    const auto geometry =
        geometryStore.getRouteGeometry(
            result,
            graph
        );

    json coordinates = json::array();

    for (const auto& point : geometry) {

        coordinates.push_back({

            point.latitude,

            point.longitude
        });
    }

    data["source"] = result.path.front();

    data["destination"] = result.path.back();

    data["distance_metres"] =
        result.totalDistance;

    data["distance_km"] =
        result.totalDistance / 1000.0;

    data["road_segments"] =
        result.edgeIds.size();

    data["path"] = result.path;

    data["edge_ids"] = result.edgeIds;

    data["geometry_points"] =
        coordinates.size();

    data["coordinates"] =
        std::move(coordinates);

    return data;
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

        std::cout << "Loading road geometry...\n";

GeometryStore geometryStore;

geometryStore.load(
    "data/geometry.csv"
);

if (geometryStore.getEdgeCount() != edgeCount) {

    throw std::runtime_error(
        "Graph and geometry edge counts differ"
    );
}

std::cout << "Geometry edges: "
          << geometryStore.getEdgeCount()
          << '\n';

std::cout << "Geometry points: "
          << geometryStore.getPointCount()
          << '\n';

        std::cout << "Nodes: "
                  << nodeCount << '\n';

        std::cout << "Directed edges: "
                  << edgeCount << '\n';

        std::cout << "Loading time: "
                  << loadingTime << " ms\n";


        // Initialize HTTP server

        httplib::Server server;

                // Serve frontend static files

        if (!server.set_mount_point(
                "/app",
                "./frontend"
            )) {

            throw std::runtime_error(
                "Unable to mount frontend directory"
            );
        }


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
    "/api/v1/stats",
    "/api/v1/node/{id}",
    "/api/v1/nearest",
    "/api/v1/route",
    "/api/v1/compare"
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

                // Compare all routing algorithms

        server.Post(
            "/api/v1/compare",

            [&graph, &geometryStore](
                const httplib::Request& request,
                httplib::Response& response
            ) {

                json body = json::parse(
                    request.body,
                    nullptr,
                    false
                );

                // Validate JSON

                if (body.is_discarded() ||
                    !body.is_object()) {

                    sendJson(
                        response,
                        {{"error", "Invalid JSON body"}},
                        400
                    );

                    return;
                }

                // Validate required fields

                if (!body.contains("source") ||
                    !body.contains("destination")) {

                    sendJson(
                        response,
                        {
                            {"error",
                             "Source and destination are required"}
                        },
                        400
                    );

                    return;
                }

                // Validate node ID types and ranges

                auto validId = [](const json& value) {

                    if (value.is_number_unsigned()) {

                        const auto id =
                            value.get<std::uint64_t>();

                        return id > 0 &&
                            id <= static_cast<std::uint64_t>(
                                std::numeric_limits<NodeId>::max()
                            );
                    }

                    return value.is_number_integer()
                        && value.get<NodeId>() > 0;
                };

                if (!validId(body["source"]) ||
                    !validId(body["destination"])) {

                    sendJson(
                        response,
                        {
                            {"error",
                             "Node IDs must be positive integers"}
                        },
                        400
                    );

                    return;
                }

                const NodeId source =
                    body["source"].get<NodeId>();

                const NodeId destination =
                    body["destination"].get<NodeId>();

                // Check whether nodes exist

                if (!graph.hasNode(source) ||
                    !graph.hasNode(destination)) {

                    sendJson(
                        response,
                        {
                            {"error",
                             "Source or destination not found"}
                        },
                        404
                    );

                    return;
                }

                try {

                    // Execute BFS

                    const RouteResult bfs =
                        Algorithms::bfs(
                            graph,
                            source,
                            destination
                        );

                    // Execute Dijkstra

                    const RouteResult dijkstra =
                        Algorithms::dijkstra(
                            graph,
                            source,
                            destination
                        );

                    // Execute A*

                    const RouteResult astar =
                        Algorithms::aStar(
                            graph,
                            source,
                            destination
                        );

                    // Verify reachability agreement

                    if (bfs.found != dijkstra.found ||
                        astar.found != dijkstra.found) {

                        sendJson(
                            response,
                            {
                                {"error",
                                 "Routing consistency check failed"}
                            },
                            500
                        );

                        return;
                    }

                    if (!dijkstra.found) {

                        sendJson(
                            response,
                            {
                                {"found", false},

                                {"error",
                                 "No route available"}
                            },
                            404
                        );

                        return;
                    }

                    // Verify shortest-distance agreement

                    const double difference =
                        std::abs(
                            dijkstra.totalDistance -
                            astar.totalDistance
                        );

                    if (difference > 1e-6) {

                        sendJson(
                            response,
                            {
                                {"error",
                                 "Shortest distance mismatch"}
                            },
                            500
                        );

                        return;
                    }

                    // Calculate geographical distance

                    const double directDistance =
                        GeoUtils::haversine(
                            graph.getNode(source),
                            graph.getNode(destination)
                        );

                    // Build comparison metrics

                    json comparison;

                    comparison["distance_agreement"] =
                        true;

                    comparison["direct_distance_metres"] =
                        directDistance;

                    comparison["distance_saved_metres"] =
                        bfs.totalDistance -
                        dijkstra.totalDistance;

                    // BFS extra distance percentage

                    if (dijkstra.totalDistance > 0.0) {

                        comparison["bfs_extra_distance_percent"] =
                            100.0 * (
                                bfs.totalDistance /
                                dijkstra.totalDistance
                                - 1.0
                            );

                    } else {

                        comparison["bfs_extra_distance_percent"] =
                            nullptr;
                    }

                    // Node exploration reduction

                    if (dijkstra.nodesExplored > 0) {

                        comparison["node_reduction_percent"] =
                            100.0 * (
                                1.0 -
                                static_cast<double>(
                                    astar.nodesExplored
                                ) /
                                dijkstra.nodesExplored
                            );
                    }

                    // Execution time comparison

                    if (dijkstra.executionTimeMs > 0.0 &&
                        astar.executionTimeMs > 0.0) {

                        comparison["time_reduction_percent"] =
                            100.0 * (
                                1.0 -
                                astar.executionTimeMs /
                                dijkstra.executionTimeMs
                            );

                        comparison["speedup"] =
                            dijkstra.executionTimeMs /
                            astar.executionTimeMs;

                    } else {

                        comparison["time_reduction_percent"] =
                            nullptr;

                        comparison["speedup"] =
                            nullptr;
                    }

                    // Construct response

                    json data;

                    data["found"] = true;

                    data["source"] = source;

                    data["destination"] = destination;

                    data["results"]["bfs"] =
                        buildRouteResponse(
                            bfs,
                            graph,
                            geometryStore
                        );

                    data["results"]["dijkstra"] =
                        buildRouteResponse(
                            dijkstra,
                            graph,
                            geometryStore
                        );

                    data["results"]["astar"] =
                        buildRouteResponse(
                            astar,
                            graph,
                            geometryStore
                        );

                    data["comparison"] =
                        std::move(comparison);

                    sendJson(response, data);

                } catch (const std::exception& error) {

                    std::cerr
                        << "Comparison API error: "
                        << error.what()
                        << '\n';

                    sendJson(
                        response,
                        {
                            {"error",
                             "Unable to compare routes"}
                        },
                        500
                    );
                }
            }
        );


        // Handle unknown endpoints

                // Retrieve node information

        server.Get(
            R"(/api/v1/node/(\d+))",

            [&graph](
                const httplib::Request& request,
                httplib::Response& response
            ) {

                NodeId id;

                try {

                    id = std::stoll(
                        request.matches[1].str()
                    );

                } catch (const std::exception&) {

                    sendJson(
                        response,
                        {{"error", "Invalid node ID"}},
                        400
                    );

                    return;
                }

                if (!graph.hasNode(id)) {

                    sendJson(
                        response,
                        {{"error", "Node not found"}},
                        404
                    );

                    return;
                }

                const Node& node =
                    graph.getNode(id);

                json data = {

                    {"node_id", node.id},

                    {"latitude", node.latitude},

                    {"longitude", node.longitude},

                    {"outgoing_edges",
                     graph.getNeighbors(id).size()}
                };

                sendJson(response, data);
            }
        );

                // Find nearest road junction

        server.Get(
            "/api/v1/nearest",

            [&graph](
                const httplib::Request& request,
                httplib::Response& response
            ) {

                if (!request.has_param("lat") ||
                    !request.has_param("lon")) {

                    sendJson(
                        response,
                        {
                            {"error",
                             "Both lat and lon are required"}
                        },
                        400
                    );

                    return;
                }

                double latitude;
                double longitude;

                try {

                    const auto latText =
                        request.get_param_value("lat");

                    const auto lonText =
                        request.get_param_value("lon");

                    std::size_t latEnd = 0;
                    std::size_t lonEnd = 0;

                    latitude = std::stod(
                        latText,
                        &latEnd
                    );

                    longitude = std::stod(
                        lonText,
                        &lonEnd
                    );

                    if (latEnd != latText.size() ||
                        lonEnd != lonText.size() ||
                        !std::isfinite(latitude) ||
                        !std::isfinite(longitude) ||
                        latitude < -90.0 ||
                        latitude > 90.0 ||
                        longitude < -180.0 ||
                        longitude > 180.0) {

                        throw std::invalid_argument(
                            "Invalid coordinates"
                        );
                    }

                } catch (const std::exception&) {

                    sendJson(
                        response,
                        {
                            {"error",
                             "Invalid latitude or longitude"}
                        },
                        400
                    );

                    return;
                }

                const auto nearest =
                    GeoUtils::findNearestNode(
                        graph,
                        latitude,
                        longitude
                    );

                const Node& node =
                    graph.getNode(nearest.nodeId);

                json data = {

                    {"node_id", node.id},

                    {"latitude", node.latitude},

                    {"longitude", node.longitude},

                    {"distance_metres",
                     nearest.distance}
                };

                sendJson(response, data);
            }
        );

                // Calculate route

        server.Post(
            "/api/v1/route",

            [&graph , &geometryStore](
                const httplib::Request& request,
                httplib::Response& response
            ) {

                json body = json::parse(
                    request.body,
                    nullptr,
                    false
                );

                if (body.is_discarded() ||
                    !body.is_object()) {

                    sendJson(
                        response,
                        {{"error", "Invalid JSON body"}},
                        400
                    );

                    return;
                }

                // Validate required fields

                if (!body.contains("source") ||
                    !body.contains("destination") ||
                    !body.contains("algorithm")) {

                    sendJson(
                        response,
                        {
                            {"error",
                             "source, destination and algorithm are required"}
                        },
                        400
                    );

                    return;
                }

                // Validate node IDs

                auto validId = [](const json& value) {

                    if (value.is_number_unsigned()) {

                        return value.get<std::uint64_t>()
                            <= static_cast<std::uint64_t>(
                                std::numeric_limits<NodeId>::max()
                            );
                    }

                    return value.is_number_integer()
                        && value.get<NodeId>() > 0;
                };

                if (!validId(body["source"]) ||
                    !validId(body["destination"]) ||
                    !body["algorithm"].is_string()) {

                    sendJson(
                        response,
                        {{"error", "Invalid input types"}},
                        400
                    );

                    return;
                }

                const NodeId source =
                    body["source"].get<NodeId>();

                const NodeId destination =
                    body["destination"].get<NodeId>();

                const std::string algorithm =
                    body["algorithm"].get<std::string>();

                if (source <= 0 || destination <= 0) {

                    sendJson(
                        response,
                        {{"error", "Node IDs must be positive"}},
                        400
                    );

                    return;
                }

                // Check node existence

                if (!graph.hasNode(source) ||
                    !graph.hasNode(destination)) {

                    sendJson(
                        response,
                        {
                            {"error",
                             "Source or destination not found"}
                        },
                        404
                    );

                    return;
                }

                RouteResult result;

                // Select routing algorithm

                if (algorithm == "bfs") {

                    result = Algorithms::bfs(
                        graph,
                        source,
                        destination
                    );

                } else if (algorithm == "dijkstra") {

                    result = Algorithms::dijkstra(
                        graph,
                        source,
                        destination
                    );

                } else if (algorithm == "astar") {

                    result = Algorithms::aStar(
                        graph,
                        source,
                        destination
                    );

                } else {

                    sendJson(
                        response,
                        {
                            {"error",
                             "Supported algorithms: bfs, dijkstra, astar"}
                        },
                        400
                    );

                    return;
                }

                // Handle unreachable destinations

                if (!result.found) {

                    sendJson(
                        response,
                        {
                            {"found", false},
                            {"error", "No route available"}
                        },
                        404
                    );

                    return;
                }

                // Convert junction IDs into coordinates

               // Retrieve actual road geometry

json coordinates = json::array();

try {

    const auto routeGeometry =
        geometryStore.getRouteGeometry(
            result,
            graph
        );

    for (const auto& point : routeGeometry) {

        coordinates.push_back({

            point.latitude,

            point.longitude
        });
    }

} catch (const std::exception& error) {

    std::cerr << "Geometry error: "
              << error.what()
              << '\n';

    sendJson(
        response,
        {
            {"error", "Unable to construct route geometry"}
        },
        500
    );

    return;
}

                // Construct final response

                json data = {

                    {"found", true},

                    {"algorithm", result.algorithm},

                    {"source", source},

                    {"destination", destination},

                    {"distance_metres",
                     result.totalDistance},

                    {"distance_km",
                     result.totalDistance / 1000.0},

                    {"road_segments",
                     result.path.size() - 1},

                    {"nodes_explored",
                     result.nodesExplored},

                    {"execution_time_ms",
                     result.executionTimeMs},

                    {"path", result.path},

{"edge_ids", result.edgeIds},

{"geometry_points", coordinates.size()},

{"coordinates", coordinates}
                };

                sendJson(response, data);
            }
        );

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