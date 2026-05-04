#ifndef FEEDBACK_TASK_H
#define FEEDBACK_TASK_H

#include <Arduino.h>
#include "../drivers/interfaces/led_interface.h"
#include "state_machine.h"
#include "ble_task.h"

class FeedbackTask {
private:
    ILed* led;
    BrushState lastState = HOME;
    unsigned long lastChange = 0;
    bool ledOn = false;
    int flashCount = 0;

    // For BLE discover mode blinks
    unsigned long lastBleBlink = 0;
    int bleBlinkState = 0;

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
        // BLE discovery takes precedence for LED
        if (bleTask.isDiscovering()) {
            unsigned long now = millis();
            if (now - lastBleBlink >= 150) {
                lastBleBlink = now;
                bleBlinkState++;
                if (bleBlinkState > 8) bleBlinkState = 0; // 8 * 150ms = 1.2s cycle
                
                // Two fast blips: on at 0, off at 1, on at 2, off at >= 3
                if (bleBlinkState == 0 || bleBlinkState == 2) {
                    setLed(true);
                } else {
                    setLed(false);
                }
            }
            return; // Skip normal feedback while discovering
        }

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
