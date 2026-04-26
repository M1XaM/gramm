#ifndef FEEDBACK_TASK_H
#define FEEDBACK_TASK_H

#include <Arduino.h>
#include "../drivers/interfaces/led_interface.h"
#include "state_machine.h"

class FeedbackTask {
private:
    ILed* led;
    BrushState lastState = HOME;
    unsigned long lastChange = 0;
    bool ledOn = false;
    int flashCount = 0;

    static const unsigned long SLOW_BLINK_MS = 500;
    static const unsigned long FAST_BLINK_MS = 100;
    static const int FINISHED_FLASHES = 3;

    void setLed(bool on) {
        if (on) led->turnOn();
        else led->turnOff();
        ledOn = on;
    }

public:
    FeedbackTask(ILed* led) : led(led) {}

    void update() {
        BrushState state = currentState;

        if (state != lastState) {
            lastState = state;
            lastChange = millis();
            flashCount = 0;
            setLed(false);
        }

        unsigned long now = millis();

        switch (state) {
            case HOME:
                if (ledOn) setLed(false);
                break;

            case LIFTED:
                if (now - lastChange >= SLOW_BLINK_MS) {
                    setLed(!ledOn);
                    lastChange = now;
                }
                break;

            case FINISHED:
                if (flashCount >= FINISHED_FLASHES * 2) {
                    if (ledOn) setLed(false);
                    break;
                }
                if (now - lastChange >= FAST_BLINK_MS) {
                    setLed(!ledOn);
                    lastChange = now;
                    flashCount++;
                }
                break;
        }
    }
};

#endif // FEEDBACK_TASK_H
