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

    // Brushing-goal pacing (during LIFTED). The goal is split into 4 equal
    // quarters: crossing the 1/4, 2/4, 3/4 marks fires a 5-blink burst; reaching
    // the full goal switches to a continuous blink until the session ends.
    int signaledQuarter = 0;      // highest quarter (1..3) already burst-signaled
    int burstTogglesLeft = 0;     // LED toggles remaining in the active burst

    // For BLE discover mode blinks
    unsigned long lastBleBlink = 0;
    int bleBlinkState = 0;

    static const unsigned long SLOW_BLINK_MS = 500;
    static const unsigned long FAST_BLINK_MS = 100;
    static const int FINISHED_FLASHES = 3;
    static const int QUARTER_BLINKS = 5;   // fast blinks per quarter milestone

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
            signaledQuarter = 0;     // restart goal pacing for the new session
            burstTogglesLeft = 0;
            setLed(false);
        }

        unsigned long now = millis();

        switch (state) {
            case HOME:
                if (ledOn) setLed(false);
                break;

            case LIFTED: {
                // Pace the session against the brushing goal. `quarter` is one
                // fourth of the goal; reaching k quarters of accumulated brushing
                // time signals milestone k.
                uint32_t goal    = BRUSHING_GOAL_SECONDS;
                uint32_t quarter = goal / 4;
                uint32_t brushed = currentSession.brushingSeconds;
                int reached = (quarter > 0) ? (int)(brushed / quarter) : 0;
                if (reached > 4) reached = 4;

                if (reached >= 4) {
                    // Goal met — blink continuously (fast) until the brush is back.
                    if (now - lastChange >= FAST_BLINK_MS) {
                        setLed(!ledOn);
                        lastChange = now;
                    }
                } else {
                    // Crossed a new 1/4, 2/4 or 3/4 mark → start a 5-blink burst.
                    if (reached > signaledQuarter) {
                        signaledQuarter = reached;
                        burstTogglesLeft = QUARTER_BLINKS * 2;  // on+off per blink
                    }
                    if (burstTogglesLeft > 0) {
                        if (now - lastChange >= FAST_BLINK_MS) {
                            setLed(!ledOn);
                            lastChange = now;
                            if (--burstTogglesLeft == 0) setLed(false);
                        }
                    } else {
                        // Idle pacing: slow blink to show the session is active.
                        if (now - lastChange >= SLOW_BLINK_MS) {
                            setLed(!ledOn);
                            lastChange = now;
                        }
                    }
                }
                break;
            }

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
