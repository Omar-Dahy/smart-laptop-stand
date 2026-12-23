# Smart Stand code review

## Selection

`stand_last/stand_last.ino` and `tessssst/tessssst.ino` had identical original SHA-256 hashes. The first is the main copy because it is a self-contained, correctly named Arduino sketch covering OLED, SD/I2S, AP uploads, dual fans/temperature and 70 LEDs. Filename chronology was not used as evidence of correctness.

The modular rewrite is a substantial refactor but defines 43 LEDs in `config/config.h`, uses `main.cpp` and nested module `.cpp` files outside an Arduino `src/` tree, and has no `.ino`, PlatformIO manifest or CMake setup. Its own `modules/web/WebServer.h` also shares a basename with the Arduino library header and needs include-resolution review. It is preserved in full as an archive, not presented as build-ready. The 43-LED component test is intentional historical scope. The TFT/Pi prototype does not integrate the audio/cooling/LED feature set. Blink, Blink_bin and test_bin are generic bring-up sketches with generated binaries, not the main implementation.

## Findings

All primary findings below refer to `firmware/stand_last/stand_last.ino`.

| Priority | Function / evidence | Consequence |
| --- | --- | --- |
| High | `loop()` calls `updateFans(temp1,temp1)` | Both fans use probe 1; probe 2 is ignored in the main automatic update. |
| High | `displayPageTwo()` calls `updateFans(temp1,temp2)` and then always `setFanSpeed(1,fan1)` / `(2,fan2)` | Rendering writes manual PWM over automatic outputs; displayed fan values are not actual automatic duty. The loop may then overwrite again. |
| High | `test_TEMP()` retains `DEVICE_DISCONNECTED_C`; `getFanSpeed()` returns zero for any temperature below 35 C | A disconnected probe can disable cooling; no sensor fault fallback. Thresholds are 0% below 35, 30% below 45, 60% below 55 and 100% thereafter. |
| High | `setupWav()` reads fixed offsets without RIFF/PCM/data-chunk validation or read-length checks | Noncanonical/truncated files can be rejected incorrectly or played incorrectly. Root scan only recognizes lowercase `.wav`, up to 50 entries. |
| High | `currentIndex` is shared across file and LED pages; page switching resets selection mode but not index; `handleConfirmButton()` indexes `wavFiles[currentIndex]` | After navigating LED choices, SD selection can use an index outside the current file count and read an empty or stale array entry. Need per-page state and bounds checks at use. |
| Medium | `sensors.requestTemperatures()`, `delay(150)` debounce, `i2s_write(...portMAX_DELAY)`, synchronous web/SD handling | Main-loop latency can starve audio and HTTP/UI work; live responsiveness needs hardware measurement. |
| Medium | `setup()` halts forever on failed SD initialization before display/AP/fan initialization | Missing/bad card prevents cooling and diagnostic UI startup. |
| Medium | `saveVolume()` is defined but never called | Preferences restores a prior/default key, but new user volume settings do not persist. |
| Medium | `getFileListHTML()`, `handlePlay()`, `handleUpload()` concatenate client filenames directly | HTML/URL escaping and path/extension/size validation are absent. Uploads replace existing SD files and can conflict with the currently playing file. This was reviewed statically; the firmware was never run. |
| Medium | `handleUpload()` POST completion callback is empty; response is sent inside upload-end processing | Response lifecycle and aborted-upload cleanup need validation. |
| Medium | `readEncoder()` uses a single direction flag | Fast transitions can be overwritten; mechanical bounce and ISR/main-loop handoff need testing. |
| Low | LED color list includes four `none` entries with no switch case; effect updates change brightness from selection 60 to default 40 | UI choices/brightness are inconsistent. Static effect is applied on selection, not periodically. |
| Low | `setFanSpeed()` reattaches LEDC each time; I2S initialization returns are ignored | Avoid repeated peripheral configuration and expose initialization errors. |

## Checks performed

- Arduino CLI 1.5.1, ESP32 core 3.3.12, `esp32:esp32:esp32`, copied primary sketch: **blocked/failed**, missing `FastLED.h` before full compilation. Dependencies were not installed or guessed. Later compiler errors remain possible.
- Dependency inventory: FastLED, U8g2, OneWire and DallasTemperature not present in the inspected default Arduino library locations. Their original versions are unknown.
- Python AST parse: both copied Python source files passed. No imports, serial connections, network changes, converters or services were run.
- Source-variant hash comparison: original integrated `stand_last` and `tessssst` identical. PCB/schematic PDF pages visually reviewed; mechanical ZIP members inspected. No editable electrical CAD source or firmware library bundle found.
- Packaging checks and original-integrity comparison are recorded in `REPOSITORY-VERIFICATION.md` after final placement.

## Requires hardware

Confirm board/module pins, probe identity/order and disconnected-probe behavior; fan driver polarity and 25 kHz duty range; SD startup failures; mono WAV playback, repeat/pause/next and upload concurrency; external biasing and button debounce on GPIO34/35; all three OLED pages and menu bounds; 70-pixel GRB order/effects, supply current and voltage levels; concurrent OLED/SD/Wi-Fi/temperature/audio timing. None of these checks was performed on hardware.
