#include "Graph.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>

// Add a new road junction

bool Graph::addNode(
    NodeId id,
    double latitude,
    double longitude
) {
    // Reject invalid coordinates

    if (!std::isfinite(latitude) ||
        !std::isfinite(longitude) ||
        latitude < -90.0 ||
        latitude > 90.0 ||
        longitude < -180.0 ||
        longitude > 180.0) {

        return false;
    }

    // Reject duplicate nodes

    if (hasNode(id)) {
        return false;
    }

    nodes.emplace(
        id,
        Node{id, latitude, longitude}
    );

    adjacencyList.try_emplace(id);

    return true;
}


// Add a road between two junctions

bool Graph::addEdge(
    NodeId source,
    NodeId destination,
    double distance,
    bool bidirectional,
    std::int64_t edgeId
) {

    if (!hasNode(source) ||
        !hasNode(destination)) {

        return false;
    }

    if (!std::isfinite(distance) ||
        distance <= 0.0) {

        return false;
    }

    // Imported edge IDs represent directed roads

    if (bidirectional && edgeId != 0) {

        return false;
    }

    adjacencyList.at(source).push_back(
        Edge{destination, distance, edgeId}
    );

    if (bidirectional) {

        adjacencyList.at(destination).push_back(
            Edge{source, distance, 0}
        );
    }

    return true;
}

// Check whether a junction exists

bool Graph::hasNode(NodeId id) const {

    return nodes.find(id) != nodes.end();
}


// Retrieve a junction

const Node& Graph::getNode(NodeId id) const {

    return nodes.at(id);
}


// Retrieve outgoing roads

const std::vector<Edge>& Graph::getNeighbors(
    NodeId id
) const {

    return adjacencyList.at(id);
}


// Count junctions

std::size_t Graph::getNodeCount() const {

    return nodes.size();
}


// Count directed edges

std::size_t Graph::getEdgeCount() const {

    std::size_t count = 0;

    for (const auto& entry : adjacencyList) {

        count += entry.second.size();
    }

    return count;
}


// Display the complete graph

void Graph::printGraph() const {

    std::cout << "\n===== ROAD NETWORK =====\n";

    for (const auto& [nodeId, edges] : adjacencyList) {

        std::cout << "Node " << nodeId << " -> ";

        if (edges.empty()) {

            std::cout << "No outgoing roads";
        }

        for (const auto& edge : edges) {

            std::cout
                << edge.destination
                << " ("
                << edge.distance
                << " m) ";
        }

        std::cout << '\n';
    }

    std::cout << "\nTotal Nodes: "
              << getNodeCount()
              << '\n';

    std::cout << "Total Directed Edges: "
              << getEdgeCount()
              << '\n';
}

std::vector<NodeId> Graph::getAllNodeIds() const {

    std::vector<NodeId> ids;

    ids.reserve(nodes.size());

    for (const auto& entry : nodes) {

        ids.push_back(entry.first);
    }

    return ids;
}