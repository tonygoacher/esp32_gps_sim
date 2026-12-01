#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <string.h>

#include "Config.h"
#include "WifiTimeSync.h"

#if __has_include("Secrets.h")
#include "Secrets.h"
#else
#error "Missing include/Secrets.h. Copy include/Secrets.example.h to include/Secrets.h and enter your Wi-Fi credentials."
#endif

namespace
{
bool hasConfiguredCredentials()
{
    return WIFI_SSID[0] != '\0' &&
           WIFI_PASSWORD[0] != '\0' &&
           strcmp(WIFI_SSID, "YOUR_WIFI_SSID") != 0 &&
           strcmp(WIFI_PASSWORD, "YOUR_WIFI_PASSWORD") != 0;
}

bool waitForWifi()
{
    const uint32_t started = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - started < WIFI_CONNECT_TIMEOUT_MS)
    {
        delay(250);
        Serial.print('.');
    }

    Serial.println();
    return WiFi.status() == WL_CONNECTED;
}

bool waitForNtpTime()
{
    const uint32_t started = millis();

    while (millis() - started < NTP_SYNC_TIMEOUT_MS)
    {
        time_t now = 0;
        time(&now);

        if (now >= MIN_VALID_NTP_EPOCH)
            return true;

        delay(250);
        Serial.print('.');
    }

    Serial.println();
    return false;
}
}

bool WifiTimeSync::connectAndSync()
{
    if (!hasConfiguredCredentials())
    {
        Serial.println("Wi-Fi credentials are not configured.");
        Serial.println("Copy include/Secrets.example.h to include/Secrets.h and edit it.");
        return false;
    }

    // Hostname must be set before starting the Wi-Fi interface.
    WiFi.setHostname("CombatLR-GPS-Sim");
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);

    if (WiFi.status() != WL_CONNECTED)
    {
        Serial.printf("Connecting to Wi-Fi network '%s'", WIFI_SSID);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

        if (!waitForWifi())
        {
            Serial.println("Wi-Fi connection timed out.");
            WiFi.disconnect();
            return false;
        }
    }

    Serial.println("Wi-Fi connected.");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

    // Configure the ESP32 system clock in UTC. NMEA timestamps must be UTC;
    // local timezone and daylight-saving offsets must not be applied.
    configTime(0, 0, NTP_SERVER_1, NTP_SERVER_2, NTP_SERVER_3);

    Serial.printf("Synchronising UTC time with %s", NTP_SERVER_1);
    if (!waitForNtpTime())
    {
        Serial.println("NTP synchronisation timed out.");
        return false;
    }

    time_t now = 0;
    time(&now);
    struct tm utc {};
    gmtime_r(&now, &utc);

    Serial.printf("NTP time synchronised: %04d-%02d-%02d %02d:%02d:%02d UTC\n",
                  utc.tm_year + 1900, utc.tm_mon + 1, utc.tm_mday,
                  utc.tm_hour, utc.tm_min, utc.tm_sec);

    return true;
}
