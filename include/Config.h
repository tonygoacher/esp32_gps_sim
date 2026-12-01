#pragma once

#include <Arduino.h>

// Joystick ADC pins. Check the pinout of your exact ESP32-C3 board.
constexpr int JOYSTICK_X_PIN = 0;
constexpr int JOYSTICK_Y_PIN = 1;

// Dedicated hardware UART for simulated GPS output.
// USB/diagnostic messages continue to use Serial; NMEA uses UART1 only.
constexpr uint8_t NMEA_UART_NUM = 1;
constexpr int SIM_TX_PIN = 4;
constexpr int SIM_RX_PIN = 5; // Reserved; currently not used.
constexpr uint32_t GPS_BAUD = 9600;

// Joystick behaviour.
constexpr float MAX_SPEED_MPS = 10.0f;
constexpr float JOYSTICK_DEAD_ZONE = 0.12f;
constexpr uint32_t JOYSTICK_SAMPLE_MS = 20; // 50 Hz.
constexpr uint32_t NMEA_UPDATE_MS = 200;    // 5 Hz.
constexpr float ADC_MAX_VALUE = 4095.0f;

constexpr bool INVERT_X_AXIS = false;
constexpr bool INVERT_Y_AXIS = true;

// Keep the joystick centred during startup calibration.
constexpr uint8_t CALIBRATION_SAMPLES = 64;

// Simulated UTC clock start; advances from millis().
constexpr int NMEA_START_YEAR = 2026;
constexpr int NMEA_START_MONTH = 12;
constexpr int NMEA_START_DAY = 1;
constexpr int NMEA_START_HOUR = 12;
constexpr int NMEA_START_MINUTE = 0;
constexpr int NMEA_START_SECOND = 0;

// GGA fields for a simulated, continuously valid fix.
constexpr int SIMULATED_SATELLITES = 8;
constexpr float SIMULATED_HDOP = 0.9f;
constexpr float SIMULATED_ALTITUDE_METRES = 100.0f;
