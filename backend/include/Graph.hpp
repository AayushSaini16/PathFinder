#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

using NodeId = std::int64_t;

// Represents a road junction
struct Node {
    NodeId id;
    double latitude;
    double longitude;
};

// Represents a road connection
struct Edge {
    NodeId destination;
    double distance;
    std::int64_t edgeId = 0;
};

// Manages the road network
class Graph {

private:

    std::unordered_map<NodeId, Node> nodes;

    std::unordered_map<NodeId, std::vector<Edge>>
        adjacencyList;

public:

    std::vector<NodeId> getAllNodeIds() const;

    // Add a new location
    bool addNode(
        NodeId id,
        double latitude,
        double longitude
    );

    // Add a road connection
    bool addEdge(
    NodeId source,
    NodeId destination,
    double distance,
    bool bidirectional = false,
    std::int64_t edgeId = 0
);

    // Check whether a node exists
    bool hasNode(NodeId id) const;

    // Retrieve geographical information
    const Node& getNode(NodeId id) const;

    // Retrieve neighbouring roads
    const std::vector<Edge>& getNeighbors(
        NodeId id
    ) const;

    // Graph statistics
    std::size_t getNodeCount() const;

    std::size_t getEdgeCount() const;

    // Display graph
    void printGraph() const;
};