# CombatLR ESP32 GPS Simulator

A standalone ESP32-C3 / PlatformIO project that turns an analogue joystick into
a simulated GPS receiver for CombatLR. It outputs standard NMEA sentences over
a dedicated hardware UART; USB serial is reserved for diagnostics.

## Features

- Analogue joystick heading (compass bearing) and speed.
- Radial centre dead zone.
- Speed proportional to joystick displacement, up to **10 m/s (36 km/h)**.
- Position starts at the centre of the exported map image.
- Movement is constrained to the four edges of the exported map image, using
  the same four-point affine calibration and source-crop transformation as
  CombatLR.
- GPRMC and GPGGA sentences with NMEA checksums at 5 Hz.
- Dedicated NMEA hardware UART (UART1); USB diagnostics remain on Serial.
- Compile-time map selection using SELECTED_MAP.

## Hardware and wiring

The target hardware is the ESP32-C3 SuperMini. PlatformIO uses the supported
`esp32-c3-devkitm-1` board definition for this module. The SuperMini exposes
GPIO0 and GPIO1 as ADC inputs, and GPIO4 is used for NMEA UART TX.

| Signal | ESP32-C3 GPIO |
|---|---:|
| Joystick X | GPIO0 |
| Joystick Y | GPIO1 |
| Joystick VCC | 3V3 |
| Joystick GND | GND |
| NMEA UART1 TX | GPIO4 |

The NMEA UART is transmit-only; no RX wire is required. The firmware passes
`-1` as the UART RX pin.

Connect simulator GPIO4 TX to the CombatLR GPS UART RX, and connect GND to GND.
Do not connect two TX pins together. Both boards must use compatible 3.3V UART
logic.

NMEA output uses the ESP32 Arduino Serial1 hardware UART (UART1), with its TX
pin and baud rate configured in include/Config.h, at **9600 baud, 8 data bits,
no parity, 1 stop bit (9600 8N1)**. It transmits on GPIO4. USB CDC-on-boot is
enabled in platformio.ini so USB serial diagnostics continue separately on
Serial at 115200 baud.

The joystick must be centred while the simulator starts: startup calibration
samples the centre position.

## Build and upload

1. Open this folder in VS Code with the PlatformIO extension installed.
2. Connect the ESP32-C3 over USB.
3. Select PlatformIO: Build.
4. Select PlatformIO: Upload.
5. Open the USB serial monitor at 115200 baud for diagnostics.

The PlatformIO environment is `esp32-c3-devkitm-1`, using the supported board
definition for the ESP32-C3 SuperMini. `ARDUINO_USB_MODE` and
`ARDUINO_USB_CDC_ON_BOOT` are enabled so the USB connector provides the
`Serial` diagnostics interface.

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

- GPRMC: valid status, position, speed in knots, course in degrees and UTC
  date/time.
- GPGGA: position, simulated fix quality 1, satellite count, HDOP and altitude.

RMC speed is converted from m/s to knots as required by NMEA. UTC time begins
at the configurable date/time in include/Config.h and advances from startup;
it is a simulated clock, not a real GPS clock.
