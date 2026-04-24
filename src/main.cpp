#include <Arduino.h>
#include "config.h"

// Pulling in Mocks for initial development
#include "test/mocks/mock_button.h"
#include "test/mocks/mock_led.h"
#include "test/mocks/mock_mic.h"
#include "test/mocks/mock_load_cell.h"

IButton* userButton;
ILed* statusLed;
IMic* recorder;
ILoadCell* scale;

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println(" --- Gramm System [MOCK MODE] --- ");

    // Initialize Mocks
    userButton = new MockButton();
    userButton->init();

    // Mapping LED
    statusLed = new MockLed(LED_PIN);
    statusLed->init();

    recorder = new MockMic();
    recorder->init();

    scale = new MockLoadCell();
    scale->init();

    Serial.println("Mock system setup complete. Ready for app logic development.");
}

void loop() {
    // Current loop just demonstrates mocks are working
    if (userButton->isPressed()) {
        Serial.println("Main: Mock Button Press Detected!");
        statusLed->toggle();
        Serial.printf("Main: Scale reading: %.2f g\n", scale->getWeight());
    }
    
    delay(100);
}
