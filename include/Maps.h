#pragma once

// Map values copied from CombatLR/Firmware/data/map.json (main).
// The playfield GPS corners define the movement quadrilateral. SourceCrop and
// reference points are retained for future map-specific coordinate transforms.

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

struct MapConfig
{
    const char* name;
    unsigned int imageWidth;
    unsigned int imageHeight;
    double metresPerPixel;

    struct
    {
        double x;
        double y;
        double width;
        double height;
    } sourceCrop;

    struct
    {
        GpsPoint centre;
        GpsPoint topLeft;
        GpsPoint topRight;
        GpsPoint bottomLeft;
        GpsPoint bottomRight;
    } playfield;

    MapReferencePoint referencePoints[4];
};

constexpr MapConfig OldhamMap =
{
    "Oldham",
    1280,
    960,
    0.18833031417992446,

    { 247.0943583333335, 59.77929166666672,
      1271.0020833333333, 953.2515625 },

    {
        { 53.551070664351435, -1.998487766912789 },
        { 53.55231646972268, -1.9975709931909587 },
        { 53.5502050084804, -1.9967435240632467 },
        { 53.551936320222474, -2.000232009762331 },
        { 53.54982485898019, -1.9994045406346193 }
    },

    {
        { 'A', 193.3333289934895, 45.150946144999985,
          { 53.552384, -1.9975548 } },
        { 'B', 2087.4893156904527, 44.41701196406717,
          { 53.5492955, -1.9963413 } },
        { 'C', 36.045196930989576, 1022.1463611384376,
          { 53.5523098, -2.0004048 } },
        { 'D', 2016.3805269908853, 932.3225014066667,
          { 53.5490001, -1.9988439 } }
    }
};

// Add further constexpr MapConfig instances here.
#define SELECTED_MAP OldhamMap
constexpr const MapConfig& ActiveMap = SELECTED_MAP;
