#ifndef MOCK_LED_H
#define MOCK_LED_H

#include "../../drivers/interfaces/led_interface.h"
#include <Arduino.h>

class MockLed : public ILed {
private:
    uint8_t pin;
    bool state = false;
public:
    explicit MockLed(uint8_t pin) : pin(pin) {}
    void init() override {
        Serial.printf("[MOCK] LED on PIN %d Initialized\n", pin);
    }
    void turnOn() override {
        if (!state) {
            Serial.printf("[MOCK] LED on PIN %d -> ON\n", pin);
            state = true;
        }
    }
    void turnOff() override {
        if (state) {
            Serial.printf("[MOCK] LED on PIN %d -> OFF\n", pin);
            state = false;
        }
    }
    void toggle() override {
        state = !state;
        Serial.printf("[MOCK] LED on PIN %d -> %s\n", pin, state ? "ON" : "OFF");
    }
};

#endif // MOCK_LED_H
