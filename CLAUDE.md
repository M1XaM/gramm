# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Repository Layout

This repo contains **two independent sub-projects** sharing a root:

- **`/` (root + `src/` + `tools/`)** — ESP32 firmware (C++/Arduino via PlatformIO) for the Gramm hardware device: an INMP441 I2S microphone, HX711 load cell, 6 LEDs, and a button.
- **`gramm-mobile/`** — Expo / React Native companion mobile app (TypeScript, expo-router, file-based routing). Currently the default Expo starter; development happens inside `app/`.

The firmware and mobile app do not currently share code. Treat them as separate build targets.

## Firmware (ESP32)

### Build / Flash Commands

All commands run from the repo root and go through the `Makefile`, which wraps PlatformIO environments defined in `platformio.ini`:

```
make build-main          # Compile main app (env: esp32dev_main)
make upload-main         # Flash main app + open serial monitor
make build-test-button   # Compile button-only test (env: esp32dev_test_button)
make upload-test-button  # Flash + monitor button test
make build-test-led      # Compile LED test
make upload-test-led     # Flash + monitor LED test
make build-test-mic      # Compile mic test
make upload-test-mic     # Flash + monitor mic test
make clean               # pio run -t clean
```

Each PlatformIO environment uses `build_src_filter` to compile only the files relevant to that target — e.g. `esp32dev_test_mic` compiles `drivers/*.cpp` plus `test/test_mic.cpp` only. When adding a new isolated test, add a new `[env:...]` section with its own `build_src_filter` rather than guarding with preprocessor macros.

Serial monitor baud is `115200` across all environments.

### Recording audio to the PC

`tools/save_audio.py` pairs with the `test_mic` target. Workflow (from the script header):
1. `make upload-test-mic`
2. Exit the serial monitor (`Ctrl-C`).
3. Run `python tools/save_audio.py` — the default port is `/dev/ttyUSB0` (edit the `PORT` constant for Windows / other platforms).
4. Press the ESP32 `EN` (reset) button.
5. Script waits for `---AUDIO_START---` / `---AUDIO_END---` markers on serial, decodes the hex stream, and writes `recording.wav` (16 kHz, 16-bit mono).

The hex-over-serial format is defined in `src/test/test_mic.cpp`; if you change the line width or framing there, update the Python parser to match.

### Firmware architecture

Driver code uses a **pure-virtual interface + concrete driver + mock** pattern so `main.cpp` can run without hardware attached:

- `src/drivers/interfaces/*.h` — abstract interfaces (`IButton`, `ILed`, `IMic`, `ILoadCell`).
- `src/drivers/*.h` — real hardware implementations (e.g. `Mic` uses `driver/i2s.h` for the INMP441).
- `src/test/mocks/*.h` — mock implementations that `Serial.println` their behavior and simulate inputs (e.g. `MockButton` fires every ~5 s via `millis() % 5000`).
- `src/main.cpp` currently wires up **mocks only** ("MOCK MODE") so app logic can be developed without a board. To switch to real hardware, swap the `Mock*` includes/`new` calls for the concrete drivers — all via the `I*` pointers already in `main.cpp`.

Pin assignments are centralized in `src/config.h`. The physical wiring these pins correspond to is documented in `README.md` (power architecture, pinout, resistor values). Peripherals are 3.3 V only — the INMP441 and ESP32 GPIOs will be damaged by 5 V. Keep `config.h` in sync with that README if pins move.

The `Mic` driver exposes both `readSample()` (one sample) and `readChunk(buffer, size)` (batch read) — use `readChunk` for continuous recording to avoid dropped samples; single-sample reads cannot keep up with 16 kHz I2S.

## Mobile App (`gramm-mobile/`)

Expo Router app. Commands run from `gramm-mobile/`:

```
npm install           # Install deps
npm start             # expo start
npm run android       # expo start --android
npm run ios           # expo start --ios
npm run web           # expo start --web
npm run lint          # expo lint
npm run reset-project # Move starter into app-example/ and create a blank app/
```

File-based routing lives in `gramm-mobile/app/`. The project is largely the Expo starter scaffolding — treat it as greenfield when adding Gramm-specific screens.
