# Example applications

Sample programs demonstrating how to use the microReticulum library. Each
subdirectory is a self-contained example with its own `src/main.cpp` and
`platformio.ini`.

Native examples (buildable via CMake on Linux, macOS, Raspberry Pi). The
CMake target name matches the directory name:

| Directory / CMake target               | What it does                                                |
|----------------------------------------|-------------------------------------------------------------|
| `udp_transport`                        | UDP-based transport node                                    |
| `udp_announce`                         | UDP announce example                                        |
| `link_native`                          | Link establishment over a native interface                  |
| `nomadnet`                             | NomadNet-style application example                          |

The CMake build also produces a shared helper library `udp_interface`
(in `examples/common/udp_interface/`) that's linked by both the UDP
examples and the interop senders in `test_interop/`.

LoRa examples (PlatformIO only — require board-specific hardware drivers):

| Directory                              | What it does                                                |
|----------------------------------------|-------------------------------------------------------------|
| `lora_transport/`                      | LoRa radio transport node                                   |
| `lora_announce/`                       | LoRa announce example                                       |
| `lora_transport_internalfs_override/`  | LoRa transport with InternalFS persistence override         |

## CMake

The native examples are built by the top-level CMake project. Configure
and build from the repository root:

Configure:
```
cmake -S . -B build
```

Build all native examples:
```
cmake --build build -j --target udp_transport udp_announce link_native nomadnet
```

Build a single example:
```
cmake --build build -j --target udp_transport
```

Run an example:
```
./build/examples/udp_transport
```

Skip building examples entirely when configuring the parent project:
```
cmake -S . -B build -DRNS_BUILD_EXAMPLES=OFF
```

The LoRa examples are intentionally excluded from the CMake build — use
PlatformIO to build those.

## PlatformIO CLI

Each example directory has its own `platformio.ini`. From inside the
example directory, build a single environment (board):
```
pio run -e native17
pio run -e ttgo-t-beam
```

Build and upload to a connected board:
```
pio run -e ttgo-t-beam -t upload
```

## Station G2

Both `lora_transport` and `lora_announce` provide explicit Station G2 region
environments:

| Environment | Frequency | Bandwidth | Spreading factor | Coding rate |
|-------------|-----------|-----------|------------------|-------------|
| `station-g2-eu868` | 869.431 MHz | 62.5 kHz | 9 | 4/8 |
| `station-g2-us915` | 915.000 MHz | 62.5 kHz | 9 | 4/8 |

Build or upload from either example directory:

```
pio run -e station-g2-eu868
pio run -e station-g2-eu868 -t upload

pio run -e station-g2-us915
pio run -e station-g2-us915 -t upload
```

The dedicated `boards/station-g2.json` definition configures the ESP32-S3 for
16 MB QIO flash, 8 MB OPI PSRAM, 80 MHz flash, a 240 MHz CPU, and native USB
CDC. At startup the examples print the detected flash and PSRAM sizes; verify
these before RF testing.

The Station G2 SX1262 setup uses the board's DIO2-controlled RF switch, 1.8 V
TCXO, 140 mA radio current limit, and external LNA. The configured power is
**SX1262 drive power**, not antenna-connector output. It defaults to 17 dBm and
the Station G2 path rejects values above 19 dBm. The vendor's indicative table
places 17 dBm drive at roughly 35.5–36 dBm connector output and 19 dBm drive at
roughly 36.5–37 dBm, depending on band and hardware. Treat these as estimates,
not calibrated measurements.

Station G2 receive reports retain RadioLib's raw RSSI and publish a nominal
antenna-side RSSI after subtracting the configured 19 dB external-LNA
correction. Serial trace output labels both values. The correction is intended
for field comparison and is not a laboratory calibration.

### OLED and button

The optional application-level status UI uses I2C SDA GPIO5, SCL GPIO6,
address `0x3c`, and GPIO38 for the button. It displays the application/profile,
radio parameters, raw and corrected RSSI, SNR, and traffic counters. A short
button press changes page; in `lora_announce`, a long press requests an
announce. Button operation remains available if no OLED is fitted.

The default controller is a 128x64 SH1106. To build for an SH1107-compatible
display, add `STATION_G2_OLED_CONTROLLER=1107`, for example:

```
PLATFORMIO_BUILD_FLAGS='-DSTATION_G2_OLED_CONTROLLER=1107' \
  pio run -e station-g2-eu868
```

The OLED is deliberately kept out of the hardware-independent
`src/microReticulum/` library; it is linked only by the Station G2 example
environments.
