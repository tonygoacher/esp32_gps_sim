#pragma once

struct JoystickState
{
    float east;
    float north;
    float magnitude;
    float speedMps;
    float headingDeg; // Compass: 0 north, 90 east.
    bool moving;
};

class Joystick
{
public:
    void begin();
    JoystickState read() const;

private:
    float _centreX = 2048.0f;
    float _centreY = 2048.0f;
};
