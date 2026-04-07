#ifndef MOCK_BUTTON_H
#define MOCK_BUTTON_H

#include "../../drivers/interfaces/button_interface.h"
#include <Arduino.h>

class MockButton : public IButton {
private:
    bool state = false;
public:
    void init() override {
        Serial.println("[MOCK] Button Initialized");
    }
    bool isPressed() override {
        // Randomly simulate a press every ~5 seconds
        if (millis() % 5000 < 50) {
            state = true;
        } else {
            state = false;
        }
        return state;
    }
};

#endif // MOCK_BUTTON_H
