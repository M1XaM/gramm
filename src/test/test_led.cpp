#include <Arduino.h>
#include "../config.h"
#include "../drivers/led.h"

// LED variable
Led* statusLed;

void setup() {
    Serial.begin(115200);
    Serial.println("Starting LED Test (Using Config) - Turning LED ON.");

    // Initialize LED using pin from config.h
    statusLed = new Led(LED_PIN);
    statusLed->init();

    // Turn it on immediately
    statusLed->turnOn();

    Serial.println("LED has been commanded ON.");
}

void loop() {
    delay(1000); // Do nothing, just keep the ESP32 alive
}
