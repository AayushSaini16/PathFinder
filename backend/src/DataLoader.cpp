#include "DataLoader.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_set>

namespace {

    void checkHeader(
        std::ifstream& file,
        const std::string& expected
    ) {

        std::string header;

        if (!std::getline(file, header)) {

            throw std::runtime_error(
                "CSV file is empty"
            );
        }

        if (!header.empty() &&
            header.back() == '\r') {

            header.pop_back();
        }

        if (header != expected) {

            throw std::runtime_error(
                "Unexpected CSV header: " + header
            );
        }
    }


    // Load all geographical junctions

    void loadNodes(
        Graph& graph,
        const std::string& filePath
    ) {

        std::ifstream file(filePath);

        if (!file.is_open()) {

            throw std::runtime_error(
                "Cannot open node file: " + filePath
            );
        }

        checkHeader(
            file,
            "id,latitude,longitude"
        );

        std::string line;

        std::size_t lineNumber = 1;

        while (std::getline(file, line)) {

            lineNumber++;

            std::istringstream stream(line);

            NodeId id;

            double latitude;
            double longitude;

            char comma1;
            char comma2;

            if (!(stream >> id
                         >> comma1
                         >> latitude
                         >> comma2
                         >> longitude)
                || comma1 != ','
                || comma2 != ','
                || !(stream >> std::ws).eof()) {

                throw std::runtime_error(
                    "Invalid node at line " +
                    std::to_string(lineNumber)
                );
            }

            if (!graph.addNode(
                    id,
                    latitude,
                    longitude
                )) {

                throw std::runtime_error(
                    "Invalid or duplicate node at line " +
                    std::to_string(lineNumber)
                );
            }
        }

        if (file.bad()) {

            throw std::runtime_error(
                "Error reading node file"
            );
        }
    }


    // Load directed road connections

    void loadEdges(
        Graph& graph,
        const std::string& filePath
    ) {

        std::ifstream file(filePath);

        if (!file.is_open()) {

            throw std::runtime_error(
                "Cannot open edge file: " + filePath
            );
        }

        checkHeader(
            file,
            "edge_id,source,destination,distance"
        );

        std::unordered_set<std::int64_t> edgeIds;

        std::string line;

        std::size_t lineNumber = 1;

        while (std::getline(file, line)) {

            lineNumber++;

            std::istringstream stream(line);

            std::int64_t edgeId;

            NodeId source;
            NodeId destination;

            double distance;

            char comma1;
            char comma2;
            char comma3;

            if (!(stream >> edgeId
                         >> comma1
                         >> source
                         >> comma2
                         >> destination
                         >> comma3
                         >> distance)
                || comma1 != ','
                || comma2 != ','
                || comma3 != ','
                || !(stream >> std::ws).eof()) {

                throw std::runtime_error(
                    "Invalid edge at line " +
                    std::to_string(lineNumber)
                );
            }

            if (edgeId <= 0 ||
                !edgeIds.insert(edgeId).second) {

                throw std::runtime_error(
                    "Invalid or duplicate edge ID at line " +
                    std::to_string(lineNumber)
                );
            }

            if (!graph.addEdge(
                    source,
                    destination,
                    distance,
                    false,
                    edgeId
                )) {

                throw std::runtime_error(
                    "Invalid road connection at line " +
                    std::to_string(lineNumber)
                );
            }
        }

        if (file.bad()) {

            throw std::runtime_error(
                "Error reading edge file"
            );
        }
    }

}


Graph DataLoader::loadGraph(
    const std::string& nodesFile,
    const std::string& edgesFile
) {

    Graph graph;

    loadNodes(graph, nodesFile);

    loadEdges(graph, edgesFile);

    if (graph.getNodeCount() == 0 ||
        graph.getEdgeCount() == 0) {

        throw std::runtime_error(
            "Road network is empty"
        );
    }

    return graph;
}

