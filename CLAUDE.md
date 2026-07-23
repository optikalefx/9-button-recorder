# Sound Board — ESP32-S3 project

A sound-board built on the **Waveshare ESP32-S3-AUDIO-Board**.

## Guiding principle: prefer libraries

**Always prefer using existing, well-maintained libraries over writing functionality
from scratch.** Before hand-rolling anything — LED timing, audio codecs, I2S setup,
Wi-Fi, buttons, file handling — check the Arduino Library Manager / ESP-IDF component
registry and the board vendor's examples first. Only write custom low-level code when
no suitable library exists, and say so explicitly when you do.

Rationale: the libraries handle hardware quirks (WS2812 RMT timing, ES8311/ES7210 codec
registers, etc.), are tested across board revisions, and keep the sketches short and
readable.

## Software

Prefer multiple files that perform a specific duty into well abstracted function calls. Do not overload functions and do not stuff everything into the main file. Each file should have a comment at the top explaining it's purpose. Each function should have a comment explaining it's purpose.

Do not over-comment with what was changed, only comment on what IS currently.

## Hardware

- **Board:** Waveshare ESP32-S3-AUDIO-Board (ESP32-S3R8, dual-core @ 240 MHz)
  - Product: https://www.waveshare.com/esp32-s3-audio-board.htm
  - Docs: https://docs.waveshare.com/ESP32-S3-AUDIO-Board
- **USB serial port:** enumerates as an Espressif ESP32-S3 USB JTAG/serial device
  (on this machine: `/dev/cu.usbmodem1301`).

### Known pin assignments

| Peripheral            | Detail                                  |
|-----------------------|-----------------------------------------|
| RGB LED ring          | 7× WS2812B, data on **GPIO38** (GRB)    |
| Audio DAC / speaker   | ES8311 codec (I2S)                      |
| Microphone array      | ES7210 ADC (I2S)                        |

> Verify pins against the official schematic/wiki before relying on them; update this
> table as more are confirmed.

## Toolchain

**Use `arduino-cli` for everything** (compile, upload, library/board management,
serial monitor) — not the Arduino IDE GUI.

- Core: `esp32:esp32` (installed 3.3.9).
- Board FQBN: **`esp32:esp32:esp32s3`** (ESP32S3 Dev Module).
- Serial port: `/dev/cu.usbmodem1301` (native USB CDC; may change on reconnect —
  confirm with `arduino-cli board list`).
- Libraries used so far:
  - **FastLED** — addressable WS2812B LED control (`arduino-cli lib install FastLED`).

### Common commands

```sh
arduino-cli board list                                              # find the port
arduino-cli compile --fqbn esp32:esp32:esp32s3 <SketchDir>
arduino-cli upload -p /dev/cu.usbmodem1301 --fqbn esp32:esp32:esp32s3 <SketchDir>
arduino-cli monitor -p /dev/cu.usbmodem1301 -c baudrate=115200      # serial monitor
```

> The board uses native USB. If a sketch needs `Serial`, compile with
> `--build-property build.extra_flags=-DARDUINO_USB_CDC_ON_BOOT=1` (or add the
> matching `USBCDC` menu option) so USB CDC serial is enabled.

## Sketches

- `LedChase/LedChase.ino` — light-chase animation across the 7-LED ring (uses FastLED).
