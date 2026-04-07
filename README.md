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
*   DT (Data): D16 (GPIO 16)
*   SCK (Clock): D4 (GPIO 4)
*   Load Cell Side: Red (E+), Black (E-), White (A-), Green (A+)

### 2. INMP441 I2S Microphone
*   VDD: 3.3V Rail
*   GND: GND Rail
*   L/R (Left/Right): GND Rail (Sets to Left Channel)
*   SCK (Serial Clock): D14 (GPIO 14)
*   WS (Word Select): D15 (GPIO 15)
*   SD (Serial Data): D32 (GPIO 32)

### 3. User Input (Button)
*   Placement: Straddle the breadboard center divider.
*   Pin 1 (Left Side): D13 (GPIO 13)
*   Pin 2 (Right Side): GND Rail

### 4. Visual Output (6x LEDs)
*   LED 1: D18 (Anode) $\rightarrow$ 220 Ohm Resistor $\rightarrow$ GND
*   LED 2: D19 (Anode) $\rightarrow$ 220 Ohm Resistor $\rightarrow$ GND
*   LED 3: D21 (Anode) $\rightarrow$ 220 Ohm Resistor $\rightarrow$ GND
*   LED 4: D22 (Anode) $\rightarrow$ 220 Ohm Resistor $\rightarrow$ GND
*   LED 5: D23 (Anode) $\rightarrow$ 220 Ohm Resistor $\rightarrow$ GND
*   LED 6: D25 (Anode) $\rightarrow$ 220 Ohm Resistor $\rightarrow$ GND

## Build & Test Commands
You can use the included `Makefile` to easily build and test different aspects of the codebase.
