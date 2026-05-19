#ifndef BUTTON_H
#define BUTTON_H

#include <Arduino.h>
#include "interfaces/button_interface.h"

class Button : public IButton {
private:
    uint8_t pin;

public:
    explicit Button(uint8_t pin) : pin(pin) {}

    void init() override {
        pinMode(pin, INPUT_PULLUP);
    }

    bool isPressed() override {
        // Logic depends on wiring: with INPUT_PULLUP a press reads LOW.
    #if defined(BUTTON_ACTIVE_LOW) && (BUTTON_ACTIVE_LOW == 0)
        return digitalRead(pin) == HIGH;
    #else
        return digitalRead(pin) == LOW;
    #endif
    }
};

#endif // BUTTON_H