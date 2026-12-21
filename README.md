# KalkiDHT11

A no-extra-library DHT11 reader for Arduino sketches. It reports temperature in °C and relative humidity in %RH, and distinguishes a wiring/timing error from a checksum error. This is for DHT11, not DHT22/AM2302 or I²C sensors.

## Install

1. In Arduino IDE select **Sketch → Include Library → Add .ZIP Library…** and choose the KalkiDHT11 ZIP. Do not import it as a sketch or extract it first.
2. Install the board package for your board, then select the board and port under **Tools**.
3. Open **File → Examples → KalkiDHT11** and select the example below. Upload it and open Serial Monitor at **115200 baud**.

Release checks passed on the build engine shipped with Arduino IDE 2.3.11 across all five listed board targets. See the [test matrix and limits](VALIDATION.md). The IDE GUI and physical sensors were not tested.

The ZIP follows Arduino's 1.5-style library layout, which is used by Arduino IDE 1.8.x and 2.x. The matching board package must support the IDE you use; availability and verification differ from board to board. The package is not a claim of compatibility with all historical IDE versions, boards, or board-package releases.

| Board | Data line in example | Example | Board package / menu choice |
| --- | --- | --- | --- |
| Arduino Uno R3 / classic ATmega328P Nano | Digital **D2** | ReadDHT11 | Arduino AVR Boards → Arduino Uno or Arduino Nano |
| Classic ESP32 DevKit V1 (ESP32-WROOM-32) | **GPIO27** | ReadESP32 | esp32 by Espressif Systems → board matching your hardware, e.g. ESP32 Dev Module |
| NodeMCU 1.0 ESP8266 (ESP-12E) | Label **D2**, which is **GPIO4** | ReadESP8266 | esp8266 → NodeMCU 1.0 (ESP-12E Module) |
| STM32F103C8T6 Blue Pill | **PA0** | ReadSTM32 | STM32 MCU based boards (official STM32duino) → Generic STM32F1 series → BluePill F103C8 |

The examples use physical pin names/numbers for those specific boards. ESP8266 D2 does **not** mean GPIO2. For a Nano upload failure after compilation, check **Tools → Processor** (some classic Nano clones use ATmega328P (Old Bootloader)). For STM32 use the official STM32duino core, not the older unofficial Roger Clark core; for legacy IDE 1.8.x, use STM32duino **older than 2.8.0**. STM32duino 2.8.0 and later requires IDE 2.x (see the linked project instructions). Common STM32 upload methods and Serial routing differ. On a basic Blue Pill setup without USB CDC, use the board's configured hardware Serial and a 3.3 V USB-to-TTL adapter; check your selected board variant/Serial routing (commonly USART1 TX PA9) and connect the adapter RX and GND. Do not use a 5 V logic adapter.

If a board package is not listed, add its official URL under **File → Preferences → Additional Boards Manager URLs**, then open Boards Manager:
 
- ESP32: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
- ESP8266: `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
- STM32: `https://raw.githubusercontent.com/stm32duino/BoardManagerFiles/main/package_stmicroelectronics_index.json`

### Wire it before switching on

**Bare four-pin DHT11:** with grille facing you and pins pointing down, the usual Aosong pin order left to right is **1 VDD, 2 DATA, 3 NC, 4 GND**. Check your own part markings/datasheet. Connect NC to nothing.

```text
Board logic rail ───────────── DHT11 VDD
        └─[ 4.7–5.1 kΩ ]─┐
Chosen GPIO ──────────────┴──── DHT11 DATA
Board GND ──────────────────── DHT11 GND
```

- Uno / classic Nano: use **5 V** for VDD and the pull-up.
- ESP32, ESP8266 and Blue Pill: use **3.3 V** for VDD and the pull-up **only if your specific DHT11 part/module is rated for 3.3 V**. Keep jumper wires short. Some DHT11 datasheet revisions specify a 3.5 V minimum, and modules may have a pull-up tied to VDD. If your sensor needs 5 V, use a suitable bidirectional level shifter and common ground. Do not connect 5 V DATA or a 5 V pull-up directly to a 3.3 V board.
- Three-pin module: follow its **VCC/DATA/GND** or **+/S/−** markings, not the bare-pin order. A module often has a pull-up already; check before adding another.
- Do not use GPIOs reserved for flash, board hardware, or boot straps. The data pin must work both as input and output.

## Use it

```cpp
#include <KalkiDHT11.h>
KalkiDHT11 sensor(2);  // change pin for your board
KalkiDHT11::Reading sample;
```

Call `sensor.begin()` in `setup()` and check the returned status. Allow sensor power-up before calling `sensor.read(sample)`. A successful call writes `sample.temperatureC` and `sample.humidityRH`. A failed call never changes the output and never returns a cached reading. `KalkiDHT11::statusText(status)` gives a friendly message. The library enforces a 1.1-second warm-up and allows attempts at least 2.1 seconds apart (including after a failed attempt); examples read every 5.1 seconds, in line with the manufacturer’s more conservative recommendation. The sensor sends its previous measurement, so the first reading after a long pause can lag the room conditions.

The sensor transaction is synchronous; budget roughly 25 ms on a working sensor. A failed pulse is individually time-bounded. This polling driver leaves interrupts enabled. Heavy Wi-Fi/RTOS or interrupt activity can interrupt the timing; treat `BAD_TIMING`, `FRAME_TIMEOUT` or `BAD_CHECKSUM` as failed reads and wait until the next normal sample. Do not call it from an interrupt handler or read the same sensor simultaneously from multiple tasks. This is not a safety or precision reference sensor.

### Troubleshoot

- **Bus held low / no sensor response:** verify pin numbering, supply, common ground and pull-up. If a GPIO is specified by a board silkscreen (e.g. D2 vs GPIO4), check the mapping.
- **Timing / checksum:** shorten leads, inspect the pull-up and the 3.3 V supply, test without background Wi-Fi/audio and try a fresh sample after the normal interval. Do not use a noisy or partially received sample.
- **Read too soon:** wait between attempts, including after failed reads.
- **No output:** set 115200 baud and ensure Serial Monitor is connected to the selected hardware serial interface.

## Vendor references

- [Aosong DHT11 product manual (vendor PDF hosted by DigiKey)](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/854/DHT11_ProdManual.pdf)
- [Aosong DHT11 3.3–5.5 V datasheet revision (vendor PDF mirror)](https://components101.com/sites/default/files/component_datasheet/DHT11-Temperature-Sensor.pdf)
- [Arduino library structure](https://docs.arduino.cc/arduino-cli/library-specification/)
- [Espressif ESP32 Arduino core installation](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)
- [ESP8266 Arduino core installation](https://arduino-esp8266.readthedocs.io/en/latest/installing.html)
- [STM32duino setup for IDE 2](https://stm32duino.github.io/latest/Getting-Started/) and [legacy IDE setup](https://stm32duino.github.io/latest/Getting-Started_V1/)

## Copyright and use

Copyright © 2026 Kalki Builds. You may download, install and use this library in Arduino IDE, including compiling it into your sketches. See the [use permission](LICENSE.md). Linked vendor documents remain third-party materials.


## Free classroom sample

Try the [20-minute Arduino Uno lab (PDF)](KalkiDHT11_Free_Uno_Sample.pdf). It includes a wiring diagram, setup steps, and a worksheet for recording three readings. The library remains free to download and use under its existing terms.
