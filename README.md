# Gramm: Smart Cup Holder

**Gramm** is an intelligent, low-tech, and passive automated verification system designed to monitor and gamify daily oral hygiene routines without the need for expensive or intrusive smart toothbrushes. Built around an ESP32 microcontroller, Gramm transforms an ordinary bathroom cup holder into a smart dental hygiene assistant.

## Overview

Gramm works with any standard manual toothbrush, operating passively from the bathroom counter to ensure compliance without requiring a change in the user's natural brushing routine. 

By utilizing weight to track session state and acoustic sensors to verify brushing intensity and duration, Gramm helps overcome the "supervision gap" often found in pediatrics and adult dental care. 

## Key Features

- **Passive Weight Sensing:** Uses an HX711 Load Cell to reliably detect when a toothbrush is picked up (starting a session) and returned (ending a session).
- **Acoustic Monitoring:** Interrogates brushing patterns, intensity, and duration using an INMP441 I2S Microphone, all processed locally on the ESP32.
- **Real-Time LED Guidance:** Provides instant visual feedback during the brushing session, guiding the user to switch mouth quadrants at timed intervals.
- **Bluetooth Low Energy (BLE) Sync:** Securely syncs brushing stats (frequency, duration, adherence) and configuration to a companion mobile application.
- **Durable & Low Maintenance:** Contains no moving parts and doesn't directly interact with water/toothpaste, ensuring high durability.
- **Universal Compatibility:** Works with any standard manual toothbrush.

## Hardware Architecture

- **Microcontroller:** ESP32 (Arduino Framework on PlatformIO)
- **Weight Sensor:** HX711 Load Cell Amplifier
- **Sound Sensor:** INMP441 I2S Microphone
- **Feedback & Control:** WS2812B/Standard LEDs & Push Button

*See [docs/WIRES.md](docs/WIRES.md) for detailed hardware pinouts and power routing.*

## Project Structure

```text
├── docs/             # Architectural and hardware documentation
├── src/              # Application source code and hardware drivers
├── test/             # Unit tests and mock implementations
├── tools/            # Utilities and helper scripts
├── Makefile          # Build and flash automation tasks
└── platformio.ini    # PlatformIO configurations
```

## Getting Started

1. **Install Dependencies:**
   Ensure you have [PlatformIO](https://platformio.org/) installed.
2. **Wiring:**
   Connect the ESP32, HX711, and INMP441 according to the specifications in `docs/WIRES.md`.
3. **Build, Flash & Monitor:**
   ```bash
   make build-main
   ```
4. **Clean Workspace:**
   ```bash
   make clean
   ```

## Mobile Integration

Gramm exposes a custom BLE Service for synchronizing session data and configuring device weights (tare, cup empty, cup full). Please refer to the [BLE Protocol Documentation](docs/BLE_PROTOCOL.md) for the primary service UUIDs and payload formats.
