#include "GeoUtils.hpp"

#include <algorithm>
#include <cmath>

namespace {

    constexpr double PI =
        3.14159265358979323846;

    constexpr double EARTH_RADIUS =
        6371000.0;
}

double GeoUtils::toRadians(double degrees) {

    return degrees * PI / 180.0;
}

double GeoUtils::haversine(
    const Node& first,
    const Node& second
) {

    const double lat1 =
        toRadians(first.latitude);

    const double lat2 =
        toRadians(second.latitude);

    const double deltaLat =
        toRadians(
            second.latitude - first.latitude
        );

    const double deltaLon =
        toRadians(
            second.longitude - first.longitude
        );

    const double sinLat =
        std::sin(deltaLat / 2.0);

    const double sinLon =
        std::sin(deltaLon / 2.0);

    double a =
        sinLat * sinLat +
        std::cos(lat1) *
        std::cos(lat2) *
        sinLon * sinLon;

    // Protect against floating-point rounding

    a = std::clamp(a, 0.0, 1.0);

    const double c =
        2.0 * std::atan2(
            std::sqrt(a),
            std::sqrt(1.0 - a)
        );

    return EARTH_RADIUS * c;
}