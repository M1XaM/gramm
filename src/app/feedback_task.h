#ifndef FEEDBACK_TASK_H
#define FEEDBACK_TASK_H

#include <Arduino.h>
#include "../drivers/interfaces/led_interface.h"
#include "state_machine.h"

class FeedbackTask {
private:
    ILed** leds;
    size_t count;
    size_t currentIndex = 0;
    unsigned long lastChange = 0;
    bool active = false;
    static const unsigned long STEP_MS = 500;

    void allOff() {
        for (size_t i = 0; i < count; i++) {
            leds[i]->turnOff();
        }
    }

public:
    FeedbackTask(ILed** leds, size_t count) : leds(leds), count(count) {}

    void update() {
        if (currentState != LIFTED) {
            if (active) {
                allOff();
                active = false;
            }
            return;
        }

        unsigned long now = millis();

        if (!active) {
            allOff();
            currentIndex = 0;
            leds[currentIndex]->turnOn();
            lastChange = now;
            active = true;
            return;
        }

        if (now - lastChange >= STEP_MS) {
            leds[currentIndex]->turnOff();
            currentIndex = (currentIndex + 1) % count;
            leds[currentIndex]->turnOn();
            lastChange = now;
        }
    }
};

#endif // FEEDBACK_TASK_H
