#include <Arduino.h>
#include <math.h>
#include <stdio.h>
#include "Config.h"
#include "NmeaGenerator.h"

// Serial1 is the ESP32-C3 UART1 hardware port. USB/debug output remains on Serial.
HardwareSerial& GpsNmeaSerial = Serial1;

namespace
{
struct UtcDateTime
{
    int year, month, day, hour, minute, second;
};

bool leapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int year, int month)
{
    static const int days[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    return month == 2 && leapYear(year) ? 29 : days[month - 1];
}

UtcDateTime currentUtc()
{
    static uint32_t lastSecond = 0;
    static UtcDateTime now = {
        NMEA_START_YEAR, NMEA_START_MONTH, NMEA_START_DAY,
        NMEA_START_HOUR, NMEA_START_MINUTE, NMEA_START_SECOND
    };

    const uint32_t elapsed = millis() / 1000;
    while (lastSecond < elapsed)
    {
        ++lastSecond;
        if (++now.second >= 60)
        {
            now.second = 0;
            if (++now.minute >= 60)
            {
                now.minute = 0;
                if (++now.hour >= 24)
                {
                    now.hour = 0;
                    if (++now.day > daysInMonth(now.year, now.month))
                    {
                        now.day = 1;
                        if (++now.month > 12)
                        {
                            now.month = 1;
                            ++now.year;
                        }
                    }
                }
            }
        }
    }
    return now;
}

void sendSentence(const char* body)
{
    uint8_t checksum = 0;
    for (const char* p = body; *p; ++p)
        checksum ^= static_cast<uint8_t>(*p);

    char sentence[160];
    snprintf(sentence, sizeof(sentence), "$%s*%02X\r\n", body, checksum);
    GpsNmeaSerial.print(sentence);
}

void formatCoordinate(double value, bool latitude, char* output, size_t length)
{
    const char hemisphere = latitude
        ? (value < 0.0 ? 'S' : 'N')
        : (value < 0.0 ? 'W' : 'E');

    value = fabs(value);
    const int degrees = static_cast<int>(value);
    const double minutes = (value - degrees) * 60.0;

    if (latitude)
        snprintf(output, length, "%02d%07.4f,%c", degrees, minutes, hemisphere);
    else
        snprintf(output, length, "%03d%07.4f,%c", degrees, minutes, hemisphere);
}
}

void NmeaGenerator::begin()
{
    GpsNmeaSerial.begin(GPS_BAUD, SERIAL_8N1, SIM_RX_PIN, SIM_TX_PIN);
}

void NmeaGenerator::send(const GpsPoint& position, float speedMps, float headingDeg)
{
    const UtcDateTime utc = currentUtc();

    char lat[24], lon[24];
    formatCoordinate(position.latitude, true, lat, sizeof(lat));
    formatCoordinate(position.longitude, false, lon, sizeof(lon));

    char timeField[20];
    char dateField[12];
    snprintf(timeField, sizeof(timeField), "%02d%02d%02d.00",
             utc.hour, utc.minute, utc.second);
    snprintf(dateField, sizeof(dateField), "%02d%02d%02d",
             utc.day, utc.month, utc.year % 100);

    // NMEA speed over ground is non-negative. For reverse travel, report
    // the reciprocal course (vehicle heading + 180 degrees).
    const float speedKnots = fabsf(speedMps) * 1.94384449f;
    float course = 0.0f;
    if (fabsf(speedMps) > 0.05f)
    {
        course = headingDeg;
        if (speedMps < 0.0f)
            course += 180.0f;
        if (course >= 360.0f)
            course -= 360.0f;
    }

    char rmc[128];
    snprintf(rmc, sizeof(rmc), "GPRMC,%s,A,%s,%s,%.2f,%.2f,%s,,,A",
             timeField, lat, lon, speedKnots, course, dateField);
    sendSentence(rmc);

    char gga[128];
    snprintf(gga, sizeof(gga), "GPGGA,%s,%s,%s,1,%02d,%.1f,%.1f,M,0.0,M,,",
             timeField, lat, lon, SIMULATED_SATELLITES,
             SIMULATED_HDOP, SIMULATED_ALTITUDE_METRES);
    sendSentence(gga);
}
