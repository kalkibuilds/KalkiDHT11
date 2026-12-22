# KalkiDHT11 0.1.0 validation

On Windows x64, all five example targets compiled and linked using official Arduino CLI **1.6.0** (commit `50a0e80da`), the build engine bundled with [Arduino IDE 2.3.11](https://github.com/arduino/arduino-ide/releases/tag/2.3.11). The portable CLI binary was verified against the publisher's SHA-256 and run with already installed board packages. This was a compile-only check; the IDE 2.3.11 GUI and physical hardware were not tested.

| Target | Board core | FQBN | Result |
| --- | --- | --- | --- |
| Uno R3 | Arduino AVR Boards 1.8.8 | `arduino:avr:uno` | Pass |
| Classic Nano (ATmega328P) | Arduino AVR Boards 1.8.8 | `arduino:avr:nano:cpu=atmega328` | Pass |
| ESP32 Dev Module (classic ESP32) | Espressif ESP32 3.3.11 | `esp32:esp32:esp32` | Pass |
| NodeMCU 1.0 (ESP-12E) | ESP8266 3.1.2 | `esp8266:esp8266:nodemcuv2` | Pass |
| Blue Pill STM32F103C8 | STM32duino 2.12.0 | `STMicroelectronics:stm32:GenF1:pnum=BLUEPILL_F103C8` | Pass |

The original Windows build input was the version 0.1.0 ZIP (SHA-256 `5a1c40666588681b9f5f9bac9c05f63fa51f818deedc9c8f14332ece978aaab6`). The public source and examples add explanation in standalone comments. After removing those new comment lines, all original source/sketch bytes match; simulated bus tests and all four example syntax checks were rerun with the commented source.

The simulated bus tests covered checksum and timer rollover, valid and malformed frames, missing or stuck lines, clipped frames, timing ambiguity, warm-up, rate limiting, and preserving the previous output variable on error. Simulated pulse tests do not establish timing on physical hardware.

Historical cross-check: the Uno and classic Nano also built with Arduino IDE 1.8.19's Arduino Builder and AVR core 1.8.3. This is not the current release validation.

## Physical bench verification checklist — 2026-12-22

The five compile-only results above are unchanged. This is a proposed bench procedure, not a completed hardware test.

- [ ] Record the exact board, board-core version, library commit and DHT11 sensor/module datasheet before wiring. Follow the [README wiring guidance](README.md), including signal-level limits, with power disconnected while changing leads.
- [ ] Upload the matching example and observe the 115200-baud Serial Monitor. Allow sensor warm-up; use the example's 5.1-second sampling interval. Record at least ten attempts with timestamps, temperature, humidity and returned status rather than hiding failed samples.
- [ ] Power off, remove only the data lead, restart and record the expected non-success status. Power off before reconnecting. Verify that the next valid response is recorded as a new sample. Do not short supply pins or exceed the part/module ratings.
- [ ] If checking measurement accuracy, compare against a suitable reference in stable conditions using the exact sensor's published tolerances. Do not infer accuracy from a successful checksum.

| Board / core | Sensor or module / supply | Successful attempts / total | Failure status / recovery | Date |
| --- | --- | --- | --- | --- |
| | | | | |

The free [Arduino Uno classroom sample](KalkiDHT11_Free_Uno_Sample.pdf) is available for initial familiarisation; completion of that worksheet is not cross-board bench validation.
