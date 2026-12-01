#pragma once

struct JoystickState
{
    // -1 = full left, +1 = full right.
    // Used as a turn-rate command; zero means maintain current heading.
    float steering;

    // -1 = full reverse, 0 = stationary, +1 = full forward.
    // Used as a direct signed velocity command.
    float throttle;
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
