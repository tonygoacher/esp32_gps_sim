#include <Arduino.h>
#include <math.h>
#include "Config.h"
#include "Joystick.h"
#include "MapBoundary.h"
#include "NmeaGenerator.h"

Joystick joystick;
MapBoundary boundary(ActiveMap);
NmeaGenerator nmea;

LocalPoint position;
JoystickState controls{};

uint32_t lastMovementUpdate = 0;
uint32_t lastNmeaUpdate = 0;
uint32_t lastDebugUpdate = 0;
constexpr double DEG_TO_RAD = 0.017453292519943295769;

void setup()
{
    Serial.begin(115200);
    delay(300);

    Serial.println();
    Serial.println("CombatLR GPS Simulator");
    Serial.printf("Map: %s\n", ActiveMap.name);
    Serial.printf("Maximum speed: %.1f m/s\n", MAX_SPEED_MPS);

    joystick.begin();
    position = boundary.startPosition();
    nmea.begin();

    // Do not integrate startup/calibration time as joystick movement.
    lastMovementUpdate = millis();
    lastNmeaUpdate = millis();
    lastDebugUpdate = millis();

    Serial.println("Joystick calibrated. Keep the stick centred during startup.");
    Serial.println("NMEA output is available on UART1 TX.");
}

void loop()
{
    const uint32_t now = millis();

    if (now - lastMovementUpdate >= JOYSTICK_SAMPLE_MS)
    {
        const float dt = (now - lastMovementUpdate) / 1000.0f;
        lastMovementUpdate = now;

        controls = joystick.read();

        if (controls.moving && dt > 0.0f)
        {
            const double distance = controls.speedMps * dt;
            const double headingRad = controls.headingDeg * DEG_TO_RAD;
            const LocalPoint proposed {
                position.east + sin(headingRad) * distance,
                position.north + cos(headingRad) * distance
            };
            position = boundary.constrainMovement(position, proposed);
        }
    }

    if (now - lastNmeaUpdate >= NMEA_UPDATE_MS)
    {
        lastNmeaUpdate = now;
        nmea.send(boundary.toGps(position),
                  controls.speedMps, controls.headingDeg);
    }

    if (now - lastDebugUpdate >= 500)
    {
        lastDebugUpdate = now;
        const GpsPoint gps = boundary.toGps(position);
        Serial.printf("Heading: %6.1f deg  Speed: %5.2f m/s  "
                      "Lat: %.7f  Lon: %.7f\n",
                      controls.headingDeg, controls.speedMps,
                      gps.latitude, gps.longitude);
    }
}
