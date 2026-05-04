# Gramm BLE Protocol

This document defines the BLE communication protocol between the Gramm ESP32 toothbrush and the mobile application.

## Service and Characteristics

**Primary Service UUID:** `12345678-1234-1234-1234-123456789012`

### 1. Weights Characteristic
**UUID:** `12345678-1234-1234-1234-123456789013`
**Permissions:** READ, WRITE

#### Payload (Write)
The device expects exactly **12 bytes of raw data** consisting of three consecutive 32-bit floats (Standard IEEE 754 layout, Little-Endian).

| Byte Offset | Type  | Description                                 |
|-------------|-------|---------------------------------------------|
| 0 - 3       | float | `empty` (Tare weight of the surface)        |
| 4 - 7       | float | `cup` (Weight of the cup)                   |
| 8 - 11      | float | `full` (Weight of the cup with toothbrush) |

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

## Discovery 
- The device advertises its name as `"Gramm"` with General Discoverable flags. 
- Discovery is activated by holding the physical button for 3 seconds.
- Discovery lasts for 20 seconds. It instantly turns off when the app connects or the timeout is reached.
