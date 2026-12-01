#include <Arduino.h>
#include <math.h>
#include <time.h>

#include "Config.h"
#include "Joystick.h"
#include "MapBoundary.h"
#include "NmeaGenerator.h"
#include "WifiTimeSync.h"

Joystick joystick;
MapBoundary boundary(ActiveMap);
NmeaGenerator nmea;
WifiTimeSync networkTime;

LocalPoint position;
JoystickState controls{};

float headingDeg = 0.0f;
float velocityMps = 0.0f;

uint32_t lastMovementUpdate = 0;
uint32_t lastNmeaUpdate = 0;
uint32_t lastDebugUpdate = 0;
constexpr double DEG_TO_RAD_FACTOR = 0.017453292519943295769;

void setup()
{
    Serial.begin(115200);
    delay(300);

    Serial.println();
    Serial.println("CombatLR GPS Simulator");
    Serial.printf("Map: %s\n", ActiveMap.name);
    Serial.printf("Maximum speed: %.1f m/s\n", MAX_SPEED_MPS);
    Serial.printf("Maximum turn rate: %.1f deg/s\n", MAX_TURN_RATE_DPS);

    // The onboard LED is off until the Wi-Fi station is connected.
    networkTime.beginStatusLed();

    if (!boundary.isValid())
    {
        Serial.println("ERROR: map calibration transform is invalid.");
        Serial.println("Check the selected MapConfig and its A-D reference points.");
        while (true)
            delay(1000);
    }

    position = boundary.startPosition();
    joystick.begin();

    // Require a working Wi-Fi connection and valid NTP time before opening
    // the NMEA UART. No NMEA data is transmitted while this loop is running.
    while (!networkTime.connectAndSync())
    {
        Serial.printf("Network/time setup failed. Retrying in %lu seconds.\n",
                      static_cast<unsigned long>(NETWORK_RETRY_DELAY_MS / 1000));
        delay(NETWORK_RETRY_DELAY_MS);
    }

    nmea.begin();

    // Do not integrate startup/network-calibration time as joystick movement.
    lastMovementUpdate = millis();
    lastNmeaUpdate = millis();
    lastDebugUpdate = millis();

    Serial.println("Joystick calibrated.");
    Serial.printf("NMEA: UART1 TX on GPIO%d, %lu baud.\n",
                  SIM_TX_PIN, static_cast<unsigned long>(GPS_BAUD));
    Serial.println("USB diagnostics: Serial at 115200 baud.");
    Serial.println("X axis = steering; Y axis = signed speed.");
    Serial.println("Onboard LED: on when Wi-Fi is connected.");
    Serial.println("NMEA transmission started with NTP-synchronised UTC.");
}

void loop()
{
    networkTime.updateStatusLed();

    const uint32_t now = millis();

    if (now - lastMovementUpdate >= JOYSTICK_SAMPLE_MS)
    {
        const float dt = (now - lastMovementUpdate) / 1000.0f;
        lastMovementUpdate = now;

        controls = joystick.read();

        // Horizontal stick position changes heading at a configurable turn
        // rate. Releasing the stick holds the resulting heading.
        headingDeg += controls.steering * MAX_TURN_RATE_DPS * dt;
        while (headingDeg < 0.0f) headingDeg += 360.0f;
        while (headingDeg >= 360.0f) headingDeg -= 360.0f;

        // Vertical stick position directly commands forward/reverse velocity.
        velocityMps = controls.throttle * MAX_SPEED_MPS;

        if (fabsf(velocityMps) > 0.001f && dt > 0.0f)
        {
            const double distance = velocityMps * dt;
            const double headingRad = headingDeg * DEG_TO_RAD_FACTOR;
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
        nmea.send(boundary.toGps(position), velocityMps, headingDeg);
    }

    if (now - lastDebugUpdate >= 500)
    {
        lastDebugUpdate = now;
        const GpsPoint gps = boundary.toGps(position);
        time_t unixTime = 0;
        time(&unixTime);
        struct tm utc {};
        gmtime_r(&unixTime, &utc);

        Serial.printf("UTC: %04d-%02d-%02d %02d:%02d:%02d  "
                      "Heading: %6.1f deg  Speed: %6.2f m/s  "
                      "Steer: %+5.2f  Throttle: %+5.2f  "
                      "Lat: %.7f  Lon: %.7f\n",
                      utc.tm_year + 1900, utc.tm_mon + 1, utc.tm_mday,
                      utc.tm_hour, utc.tm_min, utc.tm_sec,
                      headingDeg, velocityMps,
                      controls.steering, controls.throttle,
                      gps.latitude, gps.longitude);
    }
}
