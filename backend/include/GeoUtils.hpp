#pragma once

#include "Graph.hpp"

namespace GeoUtils {

    double toRadians(double degrees);

    double haversine(
        const Node& first,
        const Node& second
    );

}