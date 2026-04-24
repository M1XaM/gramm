#include <Arduino.h>
#include "../config.h"
#include "../drivers/load_cell.h"
#include "../drivers/led.h"
#include "../drivers/button.h"

LoadCell* loadCell;
Led* statusLed;
Button* button;

bool calibrationDone = false;
// Increased threshold to avoid flicker/ghost detections from sensor drift
const float THRESHOLD = 500.0; 

void setup() {
    Serial.begin(115200);
    Serial.println("Starting Load Cell Test...");

    // Initialize LED
    statusLed = new Led(LED_PIN);
    statusLed->init();
    statusLed->turnOff();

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
        statusLed->turnOff();
        delay(500); // Simple debounce
        return;     // Skip the rest of the loop for this iteration
    }

    float currentWeight = loadCell->getWeight();

    // If the weight deviates significantly from 0 (tare point), turn on LED
    if (abs(currentWeight) > THRESHOLD) {
        statusLed->turnOn();
        Serial.printf("Weight: %.2f - LED ON\n", currentWeight);
    } else {
        statusLed->turnOff();
        Serial.printf("Weight: %.2f - LED OFF\n", currentWeight);
    }
    
    delay(100);
}
