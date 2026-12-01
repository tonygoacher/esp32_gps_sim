#pragma once

// Shared types used by map headers generated from CombatLR map.json files.

struct GpsPoint
{
    double latitude;
    double longitude;
};

struct MapReferencePoint
{
    char name;
    double x;
    double y;
    GpsPoint gps;
};

struct MapSourceCrop
{
    double x;
    double y;
    double width;
    double height;
};

struct MapPlayfield
{
    GpsPoint centre;
    GpsPoint topLeft;
    GpsPoint topRight;
    GpsPoint bottomLeft;
    GpsPoint bottomRight;
};

struct MapConfig
{
    const char* name;
    unsigned int version;
    unsigned int imageWidth;
    unsigned int imageHeight;
    double rotationDegrees;
    double metresPerPixel;
    MapSourceCrop sourceCrop;
    MapPlayfield playfield;
    MapReferencePoint referencePoints[4];
};
