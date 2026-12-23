# Smart Laptop Stand

ESP32 laptop stand prototype combining local audio playback, an OLED and physical controls, two cooling fans, temperature sensing and a 70-pixel addressable LED strip. Prepared from the original project for local review; hardware operation has not been verified during this review.

**Primary implementation:** `firmware/stand_last/stand_last.ino`. This is the most complete integrated sketch: it contains all requested subsystems in one Arduino build entry point. The original `tessssst/tessssst.ino` is byte-for-byte identical, not a later independent revision. Its copy is retained under `archive/` to make that relationship explicit. The modular rewrite has only 43 LEDs configured and lacks an Arduino/PlatformIO build arrangement, so it is not the default.

## Verified in source

| Subsystem | What the selected code implements |
| --- | --- |
| ESP32 | Arduino setup/loop, SPI SD, I2S TX, I2C OLED, GPIO controls and LEDC PWM |
| OLED | U8g2 SH1106 128x64 display; SD/volume, fan and LED effect/color pages |
| Rotary encoder | Interrupt flags on A/B; volume, file selection, fan adjustment and LED menus |
| Physical controls | Encoder button cycles pages; confirm chooses tracks/settings; back short release pauses/resumes and hold of at least 800 ms selects next track |
| SD audio | Up to 50 lowercase `.wav` names in the root; mono 16-bit playback, software volume and repeat count |
| I2S | External I2S amplifier/DAC output; default 22050 Hz, reconfigured from WAV header |
| Wi-Fi | Soft AP and HTTP server on port 80; list, upload/replace, play, pause and stop |
| Cooling | Two 25 kHz, 8-bit PWM outputs; two Dallas/OneWire temperature readings; manual and attempted automatic fan modes |
| LEDs | `NUM_LEDS=70`, FastLED WS2812 GRB driver, static, rainbow, blink and wipe effects with color selection |

“Verified” here means traced in code, not observed on a powered device. The driver is named WS2812 in FastLED; physical WS2812B strip compatibility and the actual count require hardware confirmation. The AP interface is not a general file manager: there is no separate download, rename or delete endpoint. Uploading a matching filename replaces that SD file when the firmware runs.

## Architecture and layout

The ESP32 runs the web server, input handling, WAV scaling/I2S writes, temperature reads, fan PWM, LED effects and OLED redraws in a single cooperative loop. The SD card stores audio; Preferences stores a volume key, although the selected loop never calls its save function. No Raspberry Pi is required for the selected implementation.

- `firmware/stand_last/`: primary Arduino sketch and placeholder configuration.
- `examples/`: independent AP provisioning, DS18B20, fan, 43-LED, OLED/encoder, SD upload and I2S tests. Build each sketch separately. The AP example folder was corrected to match `smart_stand_iot.ino`.
- `archive/tessssst/`: identical integrated source, retained as provenance.
- `archive/modular-rewrite/Smart_Stand/`: full module hierarchy preserved as a design reference, not a configured build target.
- `archive/tft-pi-prototype/`: alternate TFT/Wi-Fi/serial/Pi experiment, not the OLED/audio/cooling product.
- `tools/audio-converter/`: Tkinter/pydub WAV preparation utility; FFmpeg executables and packaged EXEs excluded.
- `hardware/exports/`: schematic and PCB PDF exports, including drawings rescued from a generated build directory; `Untitled-1.pdf` is a PCB print sheet, not a certificate.
- `hardware/mechanical/`: STL design exports with original relative names preserved. No editable EDA project or Gerber set was found.
- `docs/`: [review](docs/REVIEW.md), [complete original inventory](docs/INVENTORY.md), [copy mapping/hashes](docs/source-manifest.json), and [sanitization changes](docs/SANITIZATION.md).

## Hardware and wiring

Code-derived connections for the selected sketch:

| Connection | ESP32 GPIO |
| --- | --- |
| WS2812/WS2812B data | 4 |
| Fan PWM 1 / 2 | 13 / 14 |
| OneWire, two temperature probes | 16 |
| SD CS / MOSI / MISO / SCK | 5 / 23 / 19 / 18 |
| I2S DOUT / BCLK / LRCLK | 22 / 26 / 25 |
| OLED SDA / SCL | 21 / 17 |
| Encoder A / B / page button | 32 / 33 / 27 |
| Confirm / back | 35 / 34 |

The schematic identifies an ESP32 30-pin module, SPI SD reader and MAX98357A amplifier. Compare the PDF nets against the table before assembly; the PDF revision and the integrated sketch are not proven to describe the same physical assembly. GPIO34/35 are configured as plain inputs and require external biasing. Use the appropriate fan driver/power circuitry and common ground; fan and LED supply sizing and the OneWire pull-up are not established by software. Do not drive fan or strip power directly from GPIOs. Confirm the exact ESP32 module because GPIO16/17 availability depends on the module.

## Dependencies and build

Local review environment: Arduino CLI **1.5.1**, installed Espressif Arduino ESP32 core **3.3.12**, generic `esp32:esp32:esp32` build target. Recorded build options under the original `tessssst/build/` name ESP32 core **3.3.7**, a generic ESP32, 4 MB flash and the **huge_app** partition scheme. These are historical artifact settings, not a locked/reproducible full build. Exact external library versions remain unknown. See `docs/build-provenance.json`.

External libraries: **FastLED**, **U8g2**, **OneWire**, **DallasTemperature**; exact original versions unknown. WiFi, WebServer, SPI, SD, Wire, Preferences and the legacy `driver/i2s.h` interface come from the ESP32 core. `ledcAttach`/pin-based `ledcWrite` indicate Arduino ESP32 3.x API expectations. Legacy I2S and the FastLED RMT5 experimental define need compatibility testing together.

1. Install/configure Arduino IDE or CLI and the ESP32 core; provide the four external libraries.
2. Copy `firmware/stand_last/config.example.h` to `config.local.h` beside it and set a private AP password. The local header is ignored by Git. Without it the sketch uses explicit placeholders.
3. Open `firmware/stand_last/stand_last.ino` in Arduino IDE, or run from the repository root:

```powershell
arduino-cli compile --fqbn esp32:esp32:esp32:PartitionScheme=huge_app --build-path build/stand firmware/stand_last
```

4. Choose the real board/flash configuration before any future upload. No hardware was flashed for repository preparation.
5. Supply a supported SD card and use root-level, simple lowercase `.wav` filenames. The parser assumes a canonical 44-byte WAV header, uncompressed 16-bit mono PCM. Variable RIFF chunks, stereo, MP3 and other formats are unsupported. 22050 Hz is the initial I2S rate; the file's header rate overrides it.
6. After a future hardware validation, join the configured AP and open its gateway address in a browser (normally `http://192.168.4.1`). The firmware provides no authentication beyond access to the AP.

The optional converter imports `pydub` and Tkinter, targets 44100 Hz/16-bit/mono, and expects `ffmpeg.exe` and `ffprobe.exe` beside the script (or in its frozen bundle). Those third-party binaries are not included. This utility was syntax-checked only.

## Review summary and verification

| Result | Evidence |
| --- | --- |
| Compile blocked | The CLI reached compilation but stopped at missing `FastLED.h`; U8g2, OneWire and DallasTemperature are also absent from the reviewed library locations. No firmware build success is claimed. |
| Python syntax passed | Two copied Python utilities parsed without importing or running them; see `docs/python-syntax-check.txt`. |
| Cooling defects | `stand_last.ino` calls `updateFans(temp1,temp1)` in `loop`; page-two drawing also overwrites automatic PWM with manual values. Disconnected probes produce a negative temperature that maps to fan off. |
| Audio/UI risks | Synchronous temperature conversion, button delays, SD writes and blocking I2S writes share one loop; no dropout-free playback claim is justified. |
| File handling risks | Fixed WAV offsets, unescaped filenames, unrestricted upload replacement and a shared menu/file index need correction. |
| Persistence missing | `saveVolume()` exists but is not called by the selected loop. |

Details, affected functions and hardware validation checklist: [docs/REVIEW.md](docs/REVIEW.md). Configuration/packaging changes are documented; runtime bugs were preserved for review.

## Media and publication decisions

Photos, screenshots, renders, demo media and audio assets are reserved for phase two: [docs/images/README.md](docs/images/README.md). Hardware drawings remain in scope. Delivery proofs containing private recipient/shipment information remain only in the original project. No completion certificate was identified. See [docs/certificates/README.md](docs/certificates/README.md) and the inventory for all exclusions.

### License

Original project software and accompanying original documentation are licensed under the [MIT License](LICENSE), copyright (c) 2026 Omar Dahy.

Third-party libraries, models, and hardware/reference materials retain their applicable rights and terms; this license does not grant rights belonging to others.

This is a local repository with no remote; no GitHub project was created or pushed.
