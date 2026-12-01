#include <math.h>
#include "MapBoundary.h"

namespace
{
constexpr double DEG_TO_RAD = 0.017453292519943295769;
constexpr double EARTH_RADIUS_M = 6371000.0;
}

MapBoundary::MapBoundary(const MapConfig& map) : _map(map)
{
    _polygon[0] = toLocal(map.playfield.topLeft);
    _polygon[1] = toLocal(map.playfield.topRight);
    _polygon[2] = toLocal(map.playfield.bottomRight);
    _polygon[3] = toLocal(map.playfield.bottomLeft);
}

LocalPoint MapBoundary::toLocal(const GpsPoint& point) const
{
    const double lat0 = _map.playfield.centre.latitude * DEG_TO_RAD;
    const double dLat = (point.latitude - _map.playfield.centre.latitude) * DEG_TO_RAD;
    const double dLon = (point.longitude - _map.playfield.centre.longitude) * DEG_TO_RAD;

    return {
        dLon * cos(lat0) * EARTH_RADIUS_M,
        dLat * EARTH_RADIUS_M
    };
}

GpsPoint MapBoundary::toGps(const LocalPoint& point) const
{
    const double lat0 = _map.playfield.centre.latitude * DEG_TO_RAD;
    return {
        _map.playfield.centre.latitude + (point.north / EARTH_RADIUS_M) / DEG_TO_RAD,
        _map.playfield.centre.longitude +
            (point.east / (EARTH_RADIUS_M * cos(lat0))) / DEG_TO_RAD
    };
}

LocalPoint MapBoundary::startPosition() const
{
    return { 0.0, 0.0 }; // Playfield centre is the local origin.
}

bool MapBoundary::contains(const LocalPoint& p) const
{
    bool inside = false;
    for (int i = 0, j = 3; i < 4; j = i++)
    {
        const LocalPoint& a = _polygon[i];
        const LocalPoint& b = _polygon[j];

        const bool crosses = ((a.north > p.north) != (b.north > p.north)) &&
            (p.east < (b.east - a.east) * (p.north - a.north) /
                      ((b.north - a.north) + 1e-15) + a.east);
        if (crosses) inside = !inside;
    }
    return inside;
}

LocalPoint MapBoundary::constrainMovement(const LocalPoint& current,
                                          const LocalPoint& proposed) const
{
    if (contains(proposed)) return proposed;

    // Find the furthest point along the movement segment that remains inside.
    double low = 0.0;
    double high = 1.0;
    for (int i = 0; i < 32; ++i)
    {
        const double t = (low + high) * 0.5;
        const LocalPoint candidate {
            current.east + (proposed.east - current.east) * t,
            current.north + (proposed.north - current.north) * t
        };

        if (contains(candidate)) low = t;
        else high = t;
    }

    // Small inward margin avoids numerical jitter at the polygon edge.
    const double t = low * 0.999999;
    return {
        current.east + (proposed.east - current.east) * t,
        current.north + (proposed.north - current.north) * t
    };
}
