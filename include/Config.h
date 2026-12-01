#pragma once

#include <Arduino.h>
#include <time.h>

// Joystick ADC pins. Check these against the pin labels on your ESP32-C3 SuperMini.
constexpr int JOYSTICK_X_PIN = 0;
constexpr int JOYSTICK_Y_PIN = 1;

// Dedicated hardware UART for simulated GPS output.
// USB/diagnostic messages continue to use Serial; NMEA uses UART1 only.
constexpr int SIM_TX_PIN = 21;
constexpr int SIM_RX_PIN = -1; // NMEA is transmit-only; leave UART RX disconnected.
constexpr uint32_t GPS_BAUD = 38400;

// Joystick behaviour.
constexpr float MAX_SPEED_MPS = 10.0f;       // Forward / reverse speed limit.
constexpr float MAX_TURN_RATE_DPS = 90.0f;   // Full left/right stick deflection.
constexpr float JOYSTICK_DEAD_ZONE = 0.12f;  // Applied independently to each axis.
constexpr uint32_t JOYSTICK_SAMPLE_MS = 20;  // 50 Hz.
constexpr uint32_t NMEA_UPDATE_MS = 200;     // 5 Hz.
constexpr float ADC_MAX_VALUE = 4095.0f;

constexpr bool INVERT_X_AXIS = true;
constexpr bool INVERT_Y_AXIS = true;

// Onboard ESP32-C3 SuperMini blue Wi-Fi status LED.
constexpr int WIFI_STATUS_LED_PIN = 8;
constexpr bool WIFI_STATUS_LED_ACTIVE_LOW = true;

// Keep the joystick centred during startup calibration.
constexpr uint8_t CALIBRATION_SAMPLES = 64;

// Wi-Fi and NTP startup requirements.
// NMEA transmission will not start until Wi-Fi is connected and UTC time is valid.
constexpr const char* NTP_SERVER_1 = "uk.pool.ntp.org";
constexpr const char* NTP_SERVER_2 = "time.google.com";
constexpr const char* NTP_SERVER_3 = "pool.ntp.org";
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 30000;
constexpr uint32_t NTP_SYNC_TIMEOUT_MS = 30000;
constexpr uint32_t NETWORK_RETRY_DELAY_MS = 5000;

// Treat timestamps earlier than 2025-01-01 UTC as unsynchronised.
constexpr time_t MIN_VALID_NTP_EPOCH = 1735689600;

// GGA fields for a simulated, continuously valid fix.
constexpr int SIMULATED_SATELLITES = 8;
constexpr float SIMULATED_HDOP = 0.9f;
constexpr float SIMULATED_ALTITUDE_METRES = 100.0f;
