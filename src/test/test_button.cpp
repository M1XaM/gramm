#include <Arduino.h>
#include "../config.h"
#include "../drivers/button.h"
#include "../drivers/led.h"

// Button variable
Button* button;

// LED variable
Led* statusLed;

void setup() {
    Serial.begin(115200);
    Serial.println("Starting Button Test (Using Config)...");

    // Initialize button
    button = new Button(BUTTON_PIN);
    button->init();

    // Initialize LED using config.h pin
    statusLed = new Led(LED_PIN);
    statusLed->init();
}

void loop() {
    if (button->isPressed()) {
        Serial.println("Button is PRESSED - turning LED ON");
        statusLed->turnOn();
    } else {
        // Serial.println("Button is RELEASED - turning LED OFF");
        statusLed->turnOff();
    }
    
    delay(50); // Small debounce/delay
}