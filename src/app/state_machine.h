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

    // Debounce. A single load-cell sample can glitch under the multi-task load
    // (or just wobble while an object is placed/removed). Acting on ONE such
    // sample produced phantom HOME->LIFTED->FINISHED cycles while the load sat
    // still. So a transition only fires once the new band has held continuously
    // for CONFIRM_MS. Time-based (not tick-count) because getWeight() now blocks
    // ~300 ms per read, so the tick period isn't fixed — milliseconds are the
    // honest unit. 1 s is well past any glitch or the brief wobble of
    // taking/putting the toothbrush; raise CONFIRM_MS to be even surer.
    static const unsigned long CONFIRM_MS = 1000;   // ~1 s of stable reading
    unsigned long liftSince = 0;   // when the lift band was first entered (0 = not in band)
    unsigned long homeSince = 0;   // when the home band was first entered (0 = not in band)
    unsigned long lastLiftedLog = 0;   // throttle for the in-session diagnostic log

public:
    StateMachine(ILoadCell* loadCell) : loadCell(loadCell) {}

    void update() {
        float weight = loadCell->getWeight();
        // Calibration uses the "Save <slot>" path: store the current live reading
        // into the requested slot. A returned 0 means the empty slot was saved —
        // re-tare the sensor so the bare holder becomes the true zero and cup/full
        // are measured relative to it.
        if (processPendingSaveSlot(weight) == 0) {
            loadCell->tare();
        }
        float liftThreshold = settingsManager.getLiftThreshold();
        float cupFloor      = settingsManager.getCupFloorThreshold();
        float homeThreshold = settingsManager.getHomeThreshold();
        unsigned long now   = millis();

        switch (currentState) {
            case HOME:
                // A genuine lift = toothbrush removed but the cup still on the
                // sensor, i.e. the reading sits in the [cupFloor, lift) band.
                // Readings below cupFloor (empty holder / fresh boot tare) are
                // ignored so a stale calibration can't auto-start a session.
                // Debounced: the band must hold continuously for CONFIRM_MS.
                if (settingsManager.isCalibrated() &&
                    weight >= cupFloor && weight < liftThreshold) {
                    if (liftSince == 0) liftSince = now;
                    if (now - liftSince >= CONFIRM_MS) {
                        liftSince = 0;
                        resetSessionLog();
                        currentSession.startTimeMs = millis();
                        currentState = LIFTED;
                        safeLog("[STATE] HOME -> LIFTED  | session started");
                    }
                } else {
                    liftSince = 0;   // left the band -> restart the timer
                }
                break;

            case LIFTED:
                // DIAGNOSTIC (throttled ~700 ms): shows whether the load cell is
                // actually being read during the session and whether putting the
                // brush back pushes the weight past the home threshold. Also logs
                // the State task's remaining stack so we can confirm it isn't
                // starved for RAM (this is the task that detects "finished").
                if (now - lastLiftedLog >= 700) {
                    lastLiftedLog = now;
                    safeLogf("[STATE] LIFTED weight=%.0f need>=%.0f heldHome=%lums | stack free=%uB",
                             weight, homeThreshold,
                             homeSince ? (now - homeSince) : 0UL,
                             (unsigned)(uxTaskGetStackHighWaterMark(NULL) * sizeof(StackType_t)));
                }
                // Debounced the same way so a single glitch back up to full
                // doesn't prematurely end an active session.
                if (weight >= homeThreshold) {
                    if (homeSince == 0) homeSince = now;
                    if (now - homeSince >= CONFIRM_MS) {
                        homeSince = 0;
                        currentSession.endTimeMs = millis();
                        currentSession.durationMs =
                            currentSession.endTimeMs - currentSession.startTimeMs;
                        currentSession.ready = true;
                        currentState = FINISHED;
                        finishedAt = millis();
                        safeLogf("[STATE] LIFTED -> FINISHED | session saved: duration=%lums, brushing=%us",
                                 currentSession.durationMs, currentSession.brushingSeconds);
                    }
                } else {
                    homeSince = 0;   // dropped back below home -> restart the timer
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
