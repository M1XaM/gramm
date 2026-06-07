#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <Arduino.h>
#include "../drivers/interfaces/load_cell_interface.h"
#include "../config.h"
#include "logger.h"
#include "session_log.h"
#include "settings.h"
#include "ble_task.h"

enum BrushState {
    HOME,
    LIFTED,
    FINISHED
};

// Single-writer (StateMachine) / multi-reader. Atomic on ESP32 — no mutex needed.
extern volatile BrushState currentState;

class StateMachine {
private:
    ILoadCell* loadCell;
    unsigned long finishedAt = 0;
    static const unsigned long FINISHED_HOLD_MS = 2000;

public:
    StateMachine(ILoadCell* loadCell) : loadCell(loadCell) {}

    void update() {
        float weight = loadCell->getWeight();
        // Push the live reading to the client (~10 Hz, this task's tick rate) so
        // the calibration screen and dev console see grams in real time. No-op
        // when no client is connected.
        bleTask.notifyLoadcell(weight);
        // If the mobile client has fired a "Save <slot>" event, capture the
        // current reading into the appropriate slot before doing anything
        // else with `weight`.
        processPendingSaveSlot(weight);
        float liftThreshold = settingsManager.getLiftThreshold();
        float cupFloor      = settingsManager.getCupFloorThreshold();
        float homeThreshold = settingsManager.getHomeThreshold();

        switch (currentState) {
            case HOME:
                // A genuine lift = toothbrush removed but the cup still on the
                // sensor, i.e. the reading sits in the [cupFloor, lift) band.
                // Readings below cupFloor (empty holder / fresh boot tare) are
                // ignored so a stale calibration can't auto-start a session.
                if (settingsManager.isCalibrated() &&
                    weight >= cupFloor && weight < liftThreshold) {
                    resetSessionLog();
                    currentSession.startTimeMs = millis();
                    currentState = LIFTED;
                    safeLog("[STATE] HOME -> LIFTED  | session started");
                }
                break;

            case LIFTED:
                if (weight >= homeThreshold) {
                    currentSession.endTimeMs = millis();
                    currentSession.durationMs =
                        currentSession.endTimeMs - currentSession.startTimeMs;
                    currentSession.ready = true;
                    currentState = FINISHED;
                    finishedAt = millis();
                    safeLogf("[STATE] LIFTED -> FINISHED | session saved: duration=%lums, brushing=%us",
                             currentSession.durationMs, currentSession.brushingSeconds);
                }
                break;

            case FINISHED:
                if (millis() - finishedAt >= FINISHED_HOLD_MS) {
                    safeLog("[STATE] Session ended. FINISHED -> HOME");
                    currentState = HOME;
                }
                break;
        }
    }
};

#endif // STATE_MACHINE_H
