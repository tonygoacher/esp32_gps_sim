#pragma once

#include "Maps.h"

struct LocalPoint
{
    double east;
    double north;
};

class MapBoundary
{
public:
    explicit MapBoundary(const MapConfig& map);
    LocalPoint startPosition() const;
    LocalPoint constrainMovement(const LocalPoint& current,
                                 const LocalPoint& proposed) const;
    GpsPoint toGps(const LocalPoint& point) const;

private:
    const MapConfig& _map;
    LocalPoint _polygon[4];

    LocalPoint toLocal(const GpsPoint& point) const;
    bool contains(const LocalPoint& point) const;
};
