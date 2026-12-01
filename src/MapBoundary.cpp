#include <math.h>
#include "MapBoundary.h"

namespace
{
constexpr double DEG_TO_RAD = 0.017453292519943295769;
constexpr double EARTH_RADIUS_M = 6371008.8;

// Solve the 3x3 normal-equation system using Gaussian elimination with
// partial pivoting. The four calibration references are least-squares fitted.
bool solve3x3(double matrix[3][4], double result[3])
{
    for (int column = 0; column < 3; ++column)
    {
        int pivot = column;
        double largest = fabs(matrix[column][column]);

        for (int row = column + 1; row < 3; ++row)
        {
            const double value = fabs(matrix[row][column]);
            if (value > largest)
            {
                largest = value;
                pivot = row;
            }
        }

        if (largest < 1.0e-12)
            return false;

        if (pivot != column)
        {
            for (int col = column; col < 4; ++col)
            {
                const double temp = matrix[column][col];
                matrix[column][col] = matrix[pivot][col];
                matrix[pivot][col] = temp;
            }
        }

        const double divisor = matrix[column][column];
        for (int col = column; col < 4; ++col)
            matrix[column][col] /= divisor;

        for (int row = 0; row < 3; ++row)
        {
            if (row == column)
                continue;

            const double factor = matrix[row][column];
            for (int col = column; col < 4; ++col)
                matrix[row][col] -= factor * matrix[column][col];
        }
    }

    result[0] = matrix[0][3];
    result[1] = matrix[1][3];
    result[2] = matrix[2][3];
    return true;
}

bool fitAffine(const double sourceX[4], const double sourceY[4],
               const double values[4], double result[3])
{
    double matrix[3][4] = {};

    for (int row = 0; row < 4; ++row)
    {
        const double valuesForRow[3] = {
            sourceX[row], sourceY[row], 1.0
        };

        for (int col = 0; col < 3; ++col)
        {
            for (int k = 0; k < 3; ++k)
                matrix[col][k] += valuesForRow[col] * valuesForRow[k];

            matrix[col][3] += valuesForRow[col] * values[row];
        }
    }

    return solve3x3(matrix, result);
}
}

MapBoundary::MapBoundary(const MapConfig& map) : _map(map)
{
    _valid = buildTransform();
}

bool MapBoundary::isValid() const
{
    return _valid;
}

LocalPoint MapBoundary::gpsToReferenceLocal(const GpsPoint& point) const
{
    return {
        (point.longitude - _longitudeA) * DEG_TO_RAD *
            _cosLatitudeA * EARTH_RADIUS_M,
        (point.latitude - _latitudeA) * DEG_TO_RAD * EARTH_RADIUS_M
    };
}

bool MapBoundary::buildTransform()
{
    if (_map.imageWidth == 0 || _map.imageHeight == 0 ||
        _map.sourceCrop.width <= 0.0 || _map.sourceCrop.height <= 0.0)
        return false;

    // Use the named calibration points rather than assuming their array order.
    const MapReferencePoint* points[4] = { nullptr, nullptr, nullptr, nullptr };
    for (const MapReferencePoint& point : _map.referencePoints)
    {
        if (point.name >= 'A' && point.name <= 'D')
            points[point.name - 'A'] = &point;
    }

    for (const MapReferencePoint* point : points)
    {
        if (point == nullptr)
            return false;
    }

    _latitudeA = points[0]->gps.latitude;
    _longitudeA = points[0]->gps.longitude;
    _cosLatitudeA = cos(_latitudeA * DEG_TO_RAD);

    double sourceX[4];
    double sourceY[4];
    double east[4];
    double north[4];

    for (int i = 0; i < 4; ++i)
    {
        sourceX[i] = points[i]->x;
        sourceY[i] = points[i]->y;

        const LocalPoint local = gpsToReferenceLocal(points[i]->gps);
        east[i] = local.east;
        north[i] = local.north;
    }

    double eastTransform[3];
    double northTransform[3];

    if (!fitAffine(sourceX, sourceY, east, eastTransform) ||
        !fitAffine(sourceX, sourceY, north, northTransform))
        return false;

    _eastPerSourceX = eastTransform[0];
    _eastPerSourceY = eastTransform[1];
    _eastOffset = eastTransform[2];

    _northPerSourceX = northTransform[0];
    _northPerSourceY = northTransform[1];
    _northOffset = northTransform[2];

    const LocalPoint centre = gpsToReferenceLocal(_map.playfield.centre);
    _centreEast = centre.east;
    _centreNorth = centre.north;

    // Reject a singular or non-finite transform.
    const double determinant =
        _eastPerSourceX * _northPerSourceY -
        _eastPerSourceY * _northPerSourceX;

    return isfinite(determinant) && fabs(determinant) > 1.0e-12;
}

LocalPoint MapBoundary::sourceToReferenceLocal(double sourceX,
                                               double sourceY) const
{
    return {
        _eastPerSourceX * sourceX +
            _eastPerSourceY * sourceY + _eastOffset,
        _northPerSourceX * sourceX +
            _northPerSourceY * sourceY + _northOffset
    };
}

bool MapBoundary::localToMapPixel(const LocalPoint& point,
                                  double& mapX, double& mapY) const
{
    if (!_valid)
        return false;

    // LocalPoint is relative to the map GPS centre. Return to the point-A
    // local coordinate system used by the four calibration references.
    const double east = point.east + _centreEast;
    const double north = point.north + _centreNorth;

    const double determinant =
        _eastPerSourceX * _northPerSourceY -
        _eastPerSourceY * _northPerSourceX;

    if (fabs(determinant) < 1.0e-12)
        return false;

    const double adjustedEast = east - _eastOffset;
    const double adjustedNorth = north - _northOffset;

    const double sourceX =
        (adjustedEast * _northPerSourceY -
         _eastPerSourceY * adjustedNorth) / determinant;

    const double sourceY =
        (_eastPerSourceX * adjustedNorth -
         adjustedEast * _northPerSourceX) / determinant;

    mapX = (sourceX - _map.sourceCrop.x) *
           (static_cast<double>(_map.imageWidth) / _map.sourceCrop.width);

    mapY = (sourceY - _map.sourceCrop.y) *
           (static_cast<double>(_map.imageHeight) / _map.sourceCrop.height);

    return isfinite(mapX) && isfinite(mapY);
}

LocalPoint MapBoundary::startPosition() const
{
    if (!_valid)
        return { 0.0, 0.0 };

    // Start at the centre of the EXPORTED MAP IMAGE, not at an arbitrary
    // GPS playfield polygon centre.
    const double sourceX = _map.sourceCrop.x + _map.sourceCrop.width * 0.5;
    const double sourceY = _map.sourceCrop.y + _map.sourceCrop.height * 0.5;

    const LocalPoint absolute = sourceToReferenceLocal(sourceX, sourceY);
    return {
        absolute.east - _centreEast,
        absolute.north - _centreNorth
    };
}

bool MapBoundary::isInsideImage(const LocalPoint& point) const
{
    double mapX = 0.0;
    double mapY = 0.0;
    if (!localToMapPixel(point, mapX, mapY))
        return false;

    // The movement boundary is the rectangular image extent itself.
    // Pixel coordinates run from the top-left image edge (0,0) to
    // the bottom-right image edge (Width,Height), inclusive.
    constexpr double EDGE_EPSILON = 1.0e-7;
    return mapX >= -EDGE_EPSILON &&
           mapY >= -EDGE_EPSILON &&
           mapX <= static_cast<double>(_map.imageWidth) + EDGE_EPSILON &&
           mapY <= static_cast<double>(_map.imageHeight) + EDGE_EPSILON;
}

LocalPoint MapBoundary::constrainMovement(const LocalPoint& current,
                                          const LocalPoint& proposed) const
{
    if (!_valid || isInsideImage(proposed))
        return proposed;

    // The image rectangle is convex. Binary-search along the movement segment
    // to find the furthest point that remains inside its four image edges.
    if (!isInsideImage(current))
        return startPosition();

    double low = 0.0;
    double high = 1.0;
    for (int i = 0; i < 40; ++i)
    {
        const double t = (low + high) * 0.5;
        const LocalPoint candidate {
            current.east + (proposed.east - current.east) * t,
            current.north + (proposed.north - current.north) * t
        };

        if (isInsideImage(candidate))
            low = t;
        else
            high = t;
    }

    // Keep a tiny inset to avoid rounding just outside the image on next poll.
    const double t = low * 0.999999;
    return {
        current.east + (proposed.east - current.east) * t,
        current.north + (proposed.north - current.north) * t
    };
}

GpsPoint MapBoundary::toGps(const LocalPoint& point) const
{
    if (!_valid)
        return _map.playfield.centre;

    const double east = point.east + _centreEast;
    const double north = point.north + _centreNorth;

    return {
        _latitudeA + north / (EARTH_RADIUS_M * DEG_TO_RAD),
        _longitudeA + east /
            (EARTH_RADIUS_M * DEG_TO_RAD * _cosLatitudeA)
    };
}
