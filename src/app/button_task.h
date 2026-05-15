#ifndef BUTTON_TASK_H
#define BUTTON_TASK_H

#include <Arduino.h>
#include "../drivers/interfaces/button_interface.h"
#include "ble_task.h"
#include "logger.h"

class ButtonTask {
private:
    IButton* btn;
    unsigned long pressStartTime = 0;
    bool isPressed = false;

public:
    ButtonTask(IButton* button) : btn(button) {}

    void update() {
        bool currentlyPressed = btn->isPressed();

        if (currentlyPressed && !isPressed) {
            // Just pressed
            isPressed = true;
            pressStartTime = millis();
            bleTask.notifyButton(true);
        } else if (!currentlyPressed && isPressed) {
            // Released
            isPressed = false;
            bleTask.notifyButton(false);
        }

        if (isPressed && !bleTask.isDiscovering()) {
            if (millis() - pressStartTime >= 3000) {
                safeLog("[BUTTON] 3s Hold Detected -> Starting BLE Discovery");
                bleTask.startAdvertising();
                // Reset press time to not trigger thousands of times
                pressStartTime = millis();
            }
        }
    }
};

#endif // BUTTON_TASK_H