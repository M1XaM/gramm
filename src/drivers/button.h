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
        // Logic depends on pulled up state: LOW means pressed.
        return digitalRead(pin) == LOW;
    }
};

#endif // BUTTON_H