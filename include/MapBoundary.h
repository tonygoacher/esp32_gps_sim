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

    bool isValid() const;
    LocalPoint startPosition() const;

    LocalPoint constrainMovement(const LocalPoint& current,
                                 const LocalPoint& proposed) const;

    GpsPoint toGps(const LocalPoint& point) const;

private:
    const MapConfig& _map;
    bool _valid = false;

    // Affine transform from SOURCE image pixels to local east/north metres,
    // matching CombatLR's MapReference / MapCoordinateService implementation.
    double _eastPerSourceX = 0.0;
    double _eastPerSourceY = 0.0;
    double _eastOffset = 0.0;

    double _northPerSourceX = 0.0;
    double _northPerSourceY = 0.0;
    double _northOffset = 0.0;

    // Local east/north position of the map's GPS centre relative to point A.
    double _centreEast = 0.0;
    double _centreNorth = 0.0;

    double _latitudeA = 0.0;
    double _longitudeA = 0.0;
    double _cosLatitudeA = 1.0;

    bool buildTransform();
    LocalPoint gpsToReferenceLocal(const GpsPoint& point) const;
    LocalPoint sourceToReferenceLocal(double sourceX, double sourceY) const;
    bool localToMapPixel(const LocalPoint& point,
                         double& mapX, double& mapY) const;
    bool isInsideImage(const LocalPoint& point) const;
};
