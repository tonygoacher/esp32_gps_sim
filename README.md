# CombatLR ESP32 GPS Simulator

A standalone ESP32-C3 / PlatformIO project that turns an analogue joystick into
a simulated GPS receiver for CombatLR. It outputs standard NMEA sentences over
UART; CombatLR does not need to know that the position is simulated.

## Features

- Analogue joystick heading (compass bearing) and speed.
- Radial centre dead zone.
- Speed proportional to joystick displacement, up to **10 m/s (36 km/h)**.
- Position starts at the selected map's playfield centre.
- Position is constrained to the quadrilateral formed by the map's four GPS
  playfield corners.
- GPRMC and GPGGA sentences with NMEA checksums at 5 Hz.
- Compile-time map selection using SELECTED_MAP.
- USB serial diagnostics at 115200 baud.

## Hardware and wiring

The default pin assignments are starting points for common ESP32-C3 DevKitM /
SuperMini boards. Check the pinout of your exact board.

| Signal | ESP32-C3 GPIO |
|---|---:|
| Joystick X | GPIO0 |
| Joystick Y | GPIO1 |
| Joystick VCC | 3V3 |
| Joystick GND | GND |
| GPS simulator UART TX | GPIO4 |
| GPS simulator UART RX (reserved) | GPIO5 |

Connect simulator GPIO4 TX to the CombatLR GPS UART RX, and connect GND to GND.
Do not connect two TX pins together. Both boards must use compatible 3.3V UART
logic.

The simulated GPS UART defaults to **9600 baud, 8 data bits, no parity, 1 stop
bit (9600 8N1)**. Change GPS_BAUD in include/Config.h if the CombatLR GPS port
is configured differently.

The joystick must be centred while the simulator starts: startup calibration
samples the centre position.

## Build and upload

1. Open this folder in VS Code with the PlatformIO extension installed.
2. Connect the ESP32-C3 over USB.
3. Select PlatformIO: Build.
4. Select PlatformIO: Upload.
5. Open the serial monitor at 115200 baud for diagnostics.

The PlatformIO environment is esp32-c3-devkitm-1.

## Selecting a map

Map definitions live in include/Maps.h. OldhamMap is populated from
CombatLR/Firmware/data/map.json on the CombatLR main branch.

Add another constexpr MapConfig for each additional map, then change:

    #define SELECTED_MAP OldhamMap

For example:

    #define SELECTED_MAP AnotherMap

The selected map is exposed as ActiveMap.

The boundary implementation uses the GPS playfield corners in this order:
top-left, top-right, bottom-right, bottom-left. It converts them into a local
east/north metre coordinate system around the playfield centre. Joystick
movement is integrated in metres and clipped to the polygon boundary. Image
dimensions, metres-per-pixel, source crop and reference points are retained
for future map-specific transformations; they are not needed for this
GPS-corner-based containment method.

## Joystick behaviour

- Deflection direction determines compass heading: 0 degrees north,
  90 degrees east, 180 degrees south, 270 degrees west.
- Deflection magnitude determines speed.
- The centre dead zone is JOYSTICK_DEAD_ZONE (default 12%).
- Outside the dead zone, speed is linearly remapped from zero to
  MAX_SPEED_MPS (default 10 m/s).
- Change INVERT_X_AXIS / INVERT_Y_AXIS if the joystick is mounted in the
  opposite orientation.

## NMEA output

The simulator emits:

- GPRMC: valid status, position, speed in knots, course in degrees and UTC
  date/time.
- GPGGA: position, simulated fix quality 1, satellite count, HDOP and altitude.

RMC speed is converted from m/s to knots as required by NMEA. UTC time begins
at the configurable date/time in include/Config.h and advances from startup;
it is a simulated clock, not a real GPS clock.

## Notes / limitations

- This initial version assumes the playfield GPS corners describe a convex
  quadrilateral and that the playfield centre lies inside it.
- The local tangent-plane approximation is appropriate for a playfield-sized
  area.
- There is no GPS receiver, RTC, Wi-Fi or network dependency.
- UART output is on Serial1; USB serial is reserved for diagnostics.
