# Gramm Project Documentation

## Power Architecture
*   Source: ESP32 Internal Regulator
*   Positive Rail (3.3V): Connect ESP32 `3V3` Pin to Breadboard Red (+) Rail.
*   Ground Rail (GND): Connect ESP32 `GND` Pin to Breadboard Blue (-) Rail.
*   Voltage Warning: All peripherals must be powered by the 3.3V rail only. Using the 5V/VIN pin will damage the INMP441 and potentially the ESP32 GPIOs.

## Peripheral Pinout & Wiring Connections

### 1. HX711 Load Cell Amplifier
*   VCC: 3.3V Rail
*   GND: GND Rail
*   DT (Data): D21 (GPIO 21)
*   SCK (Clock): D18 (GPIO 18)
*   Load Cell Side: Red (E+), Black (E-), White (A-), Green (A+)

### 2. INMP441 I2S Microphone
*   VDD: 3.3V Rail
*   GND: GND Rail
*   L/R (Left/Right): GND Rail (Sets to Left Channel)
*   SCK (Serial Clock): D15 (GPIO 15)
*   WS (Word Select): D4 (GPIO 4)
*   SD (Serial Data): D17 (GPIO 17)

### 3. User Input (Button)
*   Placement: Straddle the breadboard center divider.
*   Pin 1 (Left Side): D23 (GPIO 23)
*   Pin 2 (Right Side): GND Rail

### 4. Visual Output (1x LED)
*   LED 1: D22 (GPIO 22) $\rightarrow$ 220 Ohm Resistor $\rightarrow$ GND

## Build & Test Commands
You can use the included `Makefile` to easily build and test different aspects of the codebase.
