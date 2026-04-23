#include <Arduino.h>
#include "../config.h"
#include "../drivers/load_cell.h"
#include "../drivers/led.h"
#include "../drivers/button.h"

LoadCell* loadCell;
Led* leds[6];
Button* button;

bool calibrationDone = false;
// Increased threshold to avoid flicker/ghost detections from sensor drift
const float THRESHOLD = 500.0; 

void setup() {
    Serial.begin(115200);
    Serial.println("Starting Load Cell Test...");

    // Initialize LEDs
    uint8_t ledPins[] = {LED1_PIN, LED2_PIN, LED3_PIN, LED4_PIN, LED5_PIN, LED6_PIN};
    for (int i = 0; i < 6; i++) {
        leds[i] = new Led(ledPins[i]);
        leds[i]->init();
        leds[i]->turnOff();
    }

    // Initialize Button
    button = new Button(BUTTON_PIN);
    button->init();

    // Initialize Load Cell
    // Note: Calibration factor is 1.0 for testing raw changes
    loadCell = new LoadCell(HX711_DT_PIN, HX711_SCK_PIN, 1.0f);
    loadCell->init();

    // First second is calibration
    Serial.println("Calibrating (waiting 1 second)... Please do not touch.");
    delay(1000);
    
    // Taring will set the scale to 0
    Serial.println("Taring the scale to 0...");
    loadCell->tare();
    
    calibrationDone = true;
    Serial.println("Calibration complete. Any change in weight turns the LEDs ON.");
}

void loop() {
    if (!calibrationDone) return;

    if (button->isPressed()) {
        Serial.println("Button pressed! Re-taring to 0...");
        loadCell->tare();
        for (int i = 0; i < 6; i++) {
            leds[i]->turnOff();
        }
        delay(500); // Simple debounce
        return;     // Skip the rest of the loop for this iteration
    }

    float currentWeight = loadCell->getWeight();

    // If the weight deviates significantly from 0 (tare point), turn on LEDs
    if (abs(currentWeight) > THRESHOLD) {
        for (int i = 0; i < 6; i++) {
            leds[i]->turnOn();
        }
        Serial.printf("Weight: %.2f - LEDs ON\n", currentWeight);
    } else {
        for (int i = 0; i < 6; i++) {
            leds[i]->turnOff();
        }
        Serial.printf("Weight: %.2f - LEDs OFF\n", currentWeight);
    }
    
    delay(100);
}
