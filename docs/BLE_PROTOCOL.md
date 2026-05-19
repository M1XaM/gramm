# Gramm BLE Protocol

This document defines the BLE communication protocol between the Gramm ESP32 toothbrush and the mobile application.

## Service and Characteristics

**Primary Service UUID:** `12345678-1234-1234-1234-123456789012`

### 1. Weights Characteristic

**UUID:** `12345678-1234-1234-1234-123456789013`
**Permissions:** READ, WRITE

The Weights characteristic accepts two write payload formats, discriminated by length.

#### Payload (Write, 12 bytes) — Set all weights

Three consecutive 32-bit floats (Standard IEEE 754 layout, Little-Endian).

| Byte Offset | Type  | Description                                |
| ----------- | ----- | ------------------------------------------ |
| 0 - 3       | float | `empty` (Tare weight of the surface)       |
| 4 - 7       | float | `cup` (Weight of the cup)                  |
| 8 - 11      | float | `full` (Weight of the cup with toothbrush) |

#### Payload (Write, 1 byte) — Save current load cell into a slot

A single byte selecting which slot to populate with the live load cell reading at the next firmware tick.

| Value | Slot                  |
| ----- | --------------------- |
| `0`   | `empty`               |
| `1`   | `cup`                 |
| `2`   | `cup with toothbrush` |

The firmware reads `loadCell->getWeight()` on the next loop tick and stores it in the corresponding slot via `settingsManager.updateWeights`. Lets the client trigger calibration without needing a live weight stream.

#### Example (Swift)

```swift
var empty: Float32 = 0.0
var cup: Float32 = 15.5
var full: Float32 = 45.2

var data = Data()
withUnsafeBytes(of: &empty.bitPattern) { data.append(contentsOf: $0) }
withUnsafeBytes(of: &cup.bitPattern) { data.append(contentsOf: $0) }
withUnsafeBytes(of: &full.bitPattern) { data.append(contentsOf: $0) }
```

### 2. Time Sync Characteristic

**UUID:** `12345678-1234-1234-1234-123456789014`
**Permissions:** WRITE

#### Payload (Write)

A text string representing the current Unix Epoch timestamp in seconds.
Example: `"1714856400"`

### 3. Sessions Blob Characteristic

**UUID:** `12345678-1234-1234-1234-123456789015`
**Permissions:** READ, NOTIFY

#### Payload (Read/Notify)

A text string containing the collected brushing sessions. Multiple sessions are delimited by semicolons `;`. Each session has three fields separated by commas `,`.

**Format:** `epochTime,durationSec,brushingSec;epochTime2,durationSec2,brushingSec2;`
**Example:** `"1680001000,120,60;1680005000,130,95;"`

### 4. Live Loadcell Characteristic

**UUID:** `12345678-1234-1234-1234-123456789016`
**Permissions:** READ, NOTIFY

#### Payload (Read/Notify)

4 bytes — a single IEEE 754 float32 (Little-Endian) representing the current load cell reading in **grams**.

Pushed by the firmware's `StateMachine` task at ~10 Hz (every 100 ms) while connected.

### 5. Live Button Characteristic

**UUID:** `12345678-1234-1234-1234-123456789017`
**Permissions:** READ, NOTIFY

#### Payload (Read/Notify)

1 byte — `0x01` on press, `0x00` on release. Edge-triggered: only fires on state transitions.

### 6. Live Mic Characteristic

**UUID:** `12345678-1234-1234-1234-123456789018`
**Permissions:** READ, NOTIFY

#### Payload (Read/Notify)

1 byte — the brushing-detection probability from the on-device TFLite model, scaled to `0..100` (uint8). Pushed once per ~500 ms inference frame while the device state is `LIFTED`.

## Discovery

- Holding the physical button for 3 seconds enables discovery advertising for 20 seconds (LED feedback is handled by the firmware's discovery mode).
- If the client disconnects, the firmware starts directed advertising to the last peer (2s interval) to encourage quick reconnection.
- After 20 seconds advertising period, it also starts 2s intervals for quick reconnection.
