#pragma once

#include "Maps.h"

class NmeaGenerator
{
public:
    void begin();
    void send(const GpsPoint& position, float speedMps, float headingDeg);
};
