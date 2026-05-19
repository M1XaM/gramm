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
    unsigned long lastHoldLog = 0;
    bool isPressed = false;

public:
    ButtonTask(IButton* button) : btn(button) {}

    void update() {
        bool currentlyPressed = btn->isPressed();

        if (currentlyPressed && !isPressed) {
            isPressed = true;
            pressStartTime = millis();
            lastHoldLog = millis();
            safeLog("[BUTTON] Pressed - hold 3s to start BLE discovery");
            bleTask.notifyButton(true);
        } else if (!currentlyPressed && isPressed) {
            isPressed = false;
            unsigned long held = millis() - pressStartTime;
            safeLogf("[BUTTON] Released after %lums", held);
            bleTask.notifyButton(false);
        }

        if (isPressed) {
            unsigned long heldMs = millis() - pressStartTime;

            // Log progress every second while held
            if (millis() - lastHoldLog >= 1000) {
                lastHoldLog = millis();
                if (bleTask.isDiscovering()) {
                    safeLog("[BUTTON] Held - already discovering, release to stop");
                } else if (isBleConnected) {
                    safeLog("[BUTTON] Held - BLE connected, disconnect first");
                } else {
                    safeLogf("[BUTTON] Held %lus / 3s", heldMs / 1000);
                }
            }

            if (!bleTask.isDiscovering() && !isBleConnected && heldMs >= 3000) {
                safeLog("[BUTTON] 3s Hold -> Starting BLE Discovery");
                bleTask.startAdvertising();
                pressStartTime = millis(); // prevent re-trigger while still held
                lastHoldLog = millis();
            }
        }
    }
};

#endif // BUTTON_TASK_H