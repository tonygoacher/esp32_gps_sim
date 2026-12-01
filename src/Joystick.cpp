#include <Arduino.h>
#include <math.h>
#include "Config.h"
#include "Joystick.h"

namespace
{
float normaliseAxis(float value)
{
    value = constrain(value, -1.0f, 1.0f);

    const float magnitude = fabsf(value);
    if (magnitude <= JOYSTICK_DEAD_ZONE)
        return 0.0f;

    const float remapped =
        (magnitude - JOYSTICK_DEAD_ZONE) /
        (1.0f - JOYSTICK_DEAD_ZONE);

    return copysignf(remapped, value);
}
}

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

    Serial.printf("Joystick centre: X=%.1f Y=%.1f\n", _centreX, _centreY);
}

JoystickState Joystick::read() const
{
    const uint32_t adX = analogRead(JOYSTICK_X_PIN);
    const uint32_t adY = analogRead(JOYSTICK_Y_PIN);

    // Convert each axis independently to an approximate -1..+1 range.
    float x = (static_cast<float>(adX) - _centreX) * 2.0f / ADC_MAX_VALUE;
    float y = (static_cast<float>(adY) - _centreY) * 2.0f / ADC_MAX_VALUE;

    if (INVERT_X_AXIS) x = -x;
    if (INVERT_Y_AXIS) y = -y;

    JoystickState state{};
    state.steering = normaliseAxis(x);
    state.throttle = normaliseAxis(y);
    return state;
}
