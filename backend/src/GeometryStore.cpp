#include "GeometryStore.hpp"

#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>


void GeometryStore::load(
    const std::string& filePath
) {

    std::ifstream file(filePath);

    if (!file.is_open()) {

        throw std::runtime_error(
            "Cannot open geometry file: " + filePath
        );
    }

    std::string line;

    // Read CSV header

    if (!std::getline(file, line)) {

        throw std::runtime_error(
            "Geometry file is empty"
        );
    }

    if (!line.empty() && line.back() == '\r') {

        line.pop_back();
    }

    if (line != "edge_id,sequence,latitude,longitude") {

        throw std::runtime_error(
            "Invalid geometry CSV header"
        );
    }

    // Temporary storage for validated data

    decltype(geometries) loaded;

    std::size_t pointCount = 0;

    std::size_t lineNumber = 1;

    while (std::getline(file, line)) {

        lineNumber++;

        std::istringstream stream(line);

        std::int64_t edgeId;

        std::size_t sequence;

        double latitude;
        double longitude;

        char comma1;
        char comma2;
        char comma3;

        if (!(stream >> edgeId
                     >> comma1
                     >> sequence
                     >> comma2
                     >> latitude
                     >> comma3
                     >> longitude)
            || comma1 != ','
            || comma2 != ','
            || comma3 != ','
            || !(stream >> std::ws).eof()) {

            throw std::runtime_error(
                "Invalid geometry at line " +
                std::to_string(lineNumber)
            );
        }

        // Validate coordinates

        if (edgeId <= 0 ||
            !std::isfinite(latitude) ||
            !std::isfinite(longitude) ||
            latitude < -90.0 ||
            latitude > 90.0 ||
            longitude < -180.0 ||
            longitude > 180.0) {

            throw std::runtime_error(
                "Invalid geometry values at line " +
                std::to_string(lineNumber)
            );
        }

        auto& points = loaded[edgeId];

        // Check coordinate ordering

        if (sequence != points.size()) {

            throw std::runtime_error(
                "Invalid geometry sequence at line " +
                std::to_string(lineNumber)
            );
        }

        points.push_back(
            Coordinate{latitude, longitude}
        );

        pointCount++;
    }

    if (file.bad()) {

        throw std::runtime_error(
            "Error reading geometry file"
        );
    }

    if (loaded.empty()) {

        throw std::runtime_error(
            "No geometry records found"
        );
    }

    // Every road requires at least two points

    for (const auto& entry : loaded) {

        if (entry.second.size() < 2) {

            throw std::runtime_error(
                "Incomplete geometry for edge " +
                std::to_string(entry.first)
            );
        }
    }

    geometries.swap(loaded);

    totalPoints = pointCount;
}


// Construct the complete route geometry

std::vector<Coordinate>
GeometryStore::getRouteGeometry(
    const RouteResult& route,
    const Graph& graph
) const {

    std::vector<Coordinate> coordinates;

    if (!route.found || route.path.empty()) {

        return coordinates;
    }

    if (route.edgeIds.size() + 1 != route.path.size()) {

        throw std::runtime_error(
            "Route contains inconsistent edge IDs"
        );
    }

    // Source and destination are identical

    if (route.path.size() == 1) {

        const Node& node =
            graph.getNode(route.path.front());

        coordinates.push_back({
            node.latitude,
            node.longitude
        });

        return coordinates;
    }

    // Retrieve each selected road

    for (const auto edgeId : route.edgeIds) {

        auto it = geometries.find(edgeId);

        if (it == geometries.end()) {

            throw std::runtime_error(
                "Missing geometry for edge " +
                std::to_string(edgeId)
            );
        }

        const auto& points = it->second;

        for (const auto& point : points) {

            // Avoid duplicate connecting coordinates

            if (!coordinates.empty()) {

                const auto& last = coordinates.back();

                if (std::abs(
                        last.latitude - point.latitude
                    ) < 1e-9 &&
                    std::abs(
                        last.longitude - point.longitude
                    ) < 1e-9) {

                    continue;
                }
            }

            coordinates.push_back(point);
        }
    }

    return coordinates;
}


std::size_t GeometryStore::getEdgeCount() const {

    return geometries.size();
}


std::size_t GeometryStore::getPointCount() const {

    return totalPoints;
}