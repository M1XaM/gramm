#ifndef LED_H
#define LED_H

#include <Arduino.h>
#include "interfaces/led_interface.h"

class Led : public ILed {
private:
    uint8_t pin;

public:
    explicit Led(uint8_t pin) : pin(pin) {}

    void init() override {
        pinMode(pin, OUTPUT);
        turnOff();
    }

    void turnOn() override {
        digitalWrite(pin, HIGH);
    }

    void turnOff() override {
        digitalWrite(pin, LOW);
    }

    void toggle() override {
        digitalWrite(pin, !digitalRead(pin));
    }
};

#endif // LED_H