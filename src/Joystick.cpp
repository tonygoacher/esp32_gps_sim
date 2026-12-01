#include <Arduino.h>
#include <math.h>
#include "Config.h"
#include "Joystick.h"

void Joystick::begin()
{
    analogReadResolution(12);
    analogSetPinAttenuation(JOYSTICK_X_PIN, ADC_11db);
    analogSetPinAttenuation(JOYSTICK_Y_PIN, ADC_11db);

    uint32_t sumX = 0;
    uint32_t sumY = 0;
    for (uint8_t i = 0; i < CALIBRATION_SAMPLES; ++i)
    {
        sumX += analogRead(JOYSTICK_X_PIN);
        sumY += analogRead(JOYSTICK_Y_PIN);
        delay(5);
    }

    _centreX = static_cast<float>(sumX) / CALIBRATION_SAMPLES;
    _centreY = static_cast<float>(sumY) / CALIBRATION_SAMPLES;
}

JoystickState Joystick::read() const
{
    uint32_t adX = analogRead(JOYSTICK_X_PIN);
    uint32_t adY = analogRead(JOYSTICK_Y_PIN);
    //Serial.printf("X: %d Y:%d\n",adX,adY);
    float x = (adX - _centreX) / ADC_MAX_VALUE;
    float y = (adY - _centreY) / ADC_MAX_VALUE;

    // Normalise each axis for an approximately +/-1 full-scale deflection.
    x *= 2.0f;
    y *= 2.0f;

    if (INVERT_X_AXIS) x = -x;
    if (INVERT_Y_AXIS) y = -y;

    x = constrain(x, -1.0f, 1.0f);
    y = constrain(y, -1.0f, 1.0f);

    const float rawMagnitude = sqrtf(x * x + y * y);
    const float boundedMagnitude = fminf(rawMagnitude, 1.0f);

    JoystickState state{};
    if (boundedMagnitude <= JOYSTICK_DEAD_ZONE)
    {
        state.east = 0.0f;
        state.north = 0.0f;
        state.magnitude = 0.0f;
        state.speedMps = 0.0f;
        state.headingDeg = 0.0f;
        state.moving = false;
        return state;
    }

    const float remapped = (boundedMagnitude - JOYSTICK_DEAD_ZONE) /
                           (1.0f - JOYSTICK_DEAD_ZONE);
    const float scale = remapped / boundedMagnitude;

    state.east = x * scale;
    state.north = y * scale;
    state.magnitude = remapped;
    state.speedMps = remapped * MAX_SPEED_MPS;

    float heading = atan2f(state.east, state.north) * 180.0f / PI;
    if (heading < 0.0f) heading += 360.0f;
    state.headingDeg = heading;
    state.moving = true;
    return state;
}
