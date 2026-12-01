# CombatLR ESP32 GPS Simulator

A standalone ESP32-C3 SuperMini / PlatformIO project that turns an analogue
joystick into a simulated GPS receiver for CombatLR. It outputs standard NMEA
sentences over a dedicated hardware UART; USB serial is reserved for diagnostics.

## Features

- Analogue joystick steering and throttle.
- Left/right changes heading; forward/back controls signed speed.
- Maximum forward/reverse speed of **10 m/s (36 km/h)**.
- Position starts at the centre of the exported map image.
- Movement is constrained to the four edges of the exported map image, using
  the same four-point affine calibration and source-crop transformation as
  CombatLR.
- GPRMC and GPGGA sentences with NMEA checksums at 5 Hz.
- Dedicated NMEA hardware UART (UART1); USB diagnostics remain on Serial.
- Onboard blue LED indicates Wi-Fi connection: lit when connected, off when
  disconnected.
- Wi-Fi station connection and NTP synchronisation before NMEA transmission.
- UTC timestamps sourced from the ESP32 system clock, including milliseconds.
- Compile-time map selection using SELECTED_MAP.

## Wi-Fi credentials

Wi-Fi credentials are deliberately kept out of the repository.

1. Copy `include/Secrets.example.h` to `include/Secrets.h`.
2. Edit `WIFI_SSID` and `WIFI_PASSWORD` in `include/Secrets.h`.
3. Build and upload as normal.

`include/Secrets.h` is listed in `.gitignore`, so your credentials should not
be committed. Do not remove that ignore rule.

### Wi-Fi status LED

The blue onboard LED on the ESP32-C3 SuperMini is connected to GPIO8 and is
active-low. It stays lit while the Wi-Fi station is connected and turns off
when Wi-Fi is disconnected. The firmware updates it during connection and NTP
startup, and continues monitoring the connection while the simulator runs.

GPIO8 is also a boot-strapping pin. The firmware only configures it after
startup, leaving its reset-time state undisturbed.

At startup, the simulator:

1. Connects to the configured Wi-Fi network in station mode.
2. Starts SNTP using `uk.pool.ntp.org`, `time.google.com` and `pool.ntp.org`.
3. Waits until the system clock contains a plausible synchronised time.
4. Only then starts UART1 and begins transmitting NMEA.

If Wi-Fi or NTP is unavailable, startup retries and **does not transmit NMEA**
until both steps succeed. After the initial sync, the ESP32 system clock
continues to run without a live Wi-Fi connection; SNTP will keep correcting it
when the network is available.

NMEA timestamps are always UTC. The simulator does not apply UK local time or
daylight-saving offsets. RMC carries UTC date and time; GGA carries UTC time.
Time is read from the system clock for each transmission, with millisecond
resolution in the NMEA time field.

## Hardware and wiring

The target hardware is the ESP32-C3 SuperMini. PlatformIO uses the
`esp32-c3-devkitm-1` board definition for this module.

| Signal | ESP32-C3 GPIO |
|---|---:|
| Joystick X | GPIO0 |
| Joystick Y | GPIO1 |
| Joystick VCC | 3V3 |
| Joystick GND | GND |
| NMEA UART1 TX | GPIO21 |
| Onboard Wi-Fi status LED | GPIO8 (on-board) |

The NMEA UART is transmit-only; no RX wire is required. The firmware passes
`-1` as the UART RX pin.

Connect simulator GPIO21 TX to the CombatLR GPS UART RX, and connect GND to GND.
Do not connect two TX pins together. Both boards must use compatible 3.3V UART
logic.

NMEA output uses the ESP32 Arduino Serial1 hardware UART (UART1), at
**38400 baud, 8 data bits, no parity, 1 stop bit (38400 8N1)**. USB CDC-on-boot
is enabled in `platformio.ini` so USB serial diagnostics continue separately
on Serial at 115200 baud.

The joystick must be centred while the simulator starts: startup calibration
samples the centre position. The joystick X/Y inversion settings can be
changed in `include/Config.h`.

## Build and upload

1. Open this folder in VS Code with the PlatformIO extension installed.
2. Copy and edit `include/Secrets.example.h` as described above.
3. Connect the ESP32-C3 over USB.
4. Select PlatformIO: Build.
5. Select PlatformIO: Upload.
6. Open the USB serial monitor at 115200 baud for diagnostics.

The PlatformIO environment is `esp32-c3-devkitm-1`. USB mode and USB CDC-on-boot
are enabled so the USB connector provides the `Serial` diagnostics interface.

## Creating map headers

The Python utility converts a CombatLR map.json file into a C++ header
containing a constexpr MapConfig. It uses only the Python standard library.

Run it from the repository root:

    python create_map_header.py path/to/map.json include/maps/MapName.h

The second argument is the output header path. The output directory is created
when needed, and .h is added when the supplied filename has no extension.
The C++ map symbol is derived from the output filename: for example,
Oldham.h generates OldhamMap, while Dovestone.h generates DovestoneMap.

The script reads the map version, image dimensions, metres-per-pixel, source
crop, optional rotation (defaults to 0 degrees if omitted), playfield GPS
coordinates and four calibration reference points. It validates required
fields and reports malformed or incomplete map files without writing a
partial header.

After generating a map header, register it in include/Maps.h and select it:

    #include "maps/Dovestone.h"
    #define SELECTED_MAP DovestoneMap

The default Oldham map header was generated from
CombatLR/Firmware/data/map.json on the CombatLR main branch. Generated
headers should not be edited by hand; update the source JSON and rerun the
script instead.

## Map boundary geometry

**Movement is bounded by the rectangular edges of the exported map image**:
0 to Image.Width horizontally and 0 to Image.Height vertically. It is not
bounded by a separately defined playfield polygon.

To do this accurately, MapBoundary reproduces CombatLR's coordinate transform:

1. Fit the source-image-pixel to local east/north affine transform using the
   four A-D GPS calibration points.
2. Apply SourceCrop to convert between source-image coordinates and exported
   map-image pixels.
3. Convert each joystick movement into the local map coordinate system and
   check its resulting exported pixel position against the image rectangle.
4. Clip movement at the first image edge encountered.

The image rectangle is rotated geographically according to the calibration
transform; it is still the four straight edges of the displayed/exported image.
For the Oldham map, the four Playfield corner GPS values in map.json correspond
to the transformed image corners: (0,0), (1280,0), (0,960), and (1280,960).

The map image centre is used as the starting position.

## Joystick behaviour

The joystick axes operate independently, like a simple steering wheel and
throttle:

- Left/right (X axis) changes heading at up to MAX_TURN_RATE_DPS (default
  90 degrees per second at full deflection). Releasing X holds the current
  heading; it does not steer back to north.
- Forward/back (Y axis) directly commands signed velocity. Centre is stopped,
  forward ranges from 0 to +MAX_SPEED_MPS, and backward ranges from 0 to
  -MAX_SPEED_MPS.
- Each axis has its own centre dead zone (JOYSTICK_DEAD_ZONE, default 12%).
- Change INVERT_X_AXIS / INVERT_Y_AXIS if the joystick is mounted in the
  opposite orientation.
- MAX_TURN_RATE_DPS and MAX_SPEED_MPS are configurable in include/Config.h.

When reversing, the position moves opposite to the vehicle heading. The NMEA
RMC sentence reports positive speed over ground and the reciprocal course,
rather than a negative speed.

## NMEA output

The simulator emits:

- GPRMC: valid status, position, speed in knots, course in degrees, UTC time
  and UTC date.
- GPGGA: position, simulated fix quality 1, satellite count, HDOP, altitude
  and UTC time.

RMC speed is converted from m/s to knots as required by NMEA. Each sentence
uses the current NTP-synchronised system time.
