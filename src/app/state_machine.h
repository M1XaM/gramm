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
    // still. So the LIFT (start) transition only fires once the band has held
    // continuously for CONFIRM_MS. Time-based (not tick-count) because getWeight()
    // blocks while it reads, so the tick period isn't fixed — milliseconds are the
    // honest unit. 1 s is well past any glitch or the brief wobble of taking the
    // toothbrush out; raise CONFIRM_MS to be even surer.
    static const unsigned long CONFIRM_MS = 1000;   // ~1 s of stable reading (lift)
    unsigned long liftSince = 0;   // when the lift band was first entered (0 = not in band)
    unsigned long lastLiftedLog = 0;   // throttle for the in-session diagnostic log

    // RETURN ("brush put back") detection — a tolerant leaky score, NOT a strict
    // "continuously above for 1 s". During a session getWeight() blocks ~300 ms,
    // so the State task only samples ~2–3 times/sec; with a light brush the return
    // reading hovers right at homeThreshold and a single noisy dip below it used
    // to wipe the whole timer (`homeSince = 0`), so the second never accumulated
    // and the session never ended. Instead we score: each sample at/above the
    // threshold +1, each below -1 (floored at 0). The session ends once the score
    // reaches RETURN_SCORE_NEEDED, so the return survives the odd dip but still
    // needs the weight to sit predominantly high for ~1 s of samples. The score
    // starts at 0 on lift (weight is down at cup then, nowhere near the threshold,
    // so the lift transient can't pre-charge it).
    static const int RETURN_SCORE_NEEDED = 3;
    int returnScore = 0;

    // Sliding-window median of the LIFTED weight. During a session the HX711 read
    // (a timing-sensitive bit-bang) shares the chip with the I2S mic and TFLite
    // inference streaming the model out of flash on the other core; bus/cache
    // contention occasionally stretches the read's clock and corrupts a sample, so
    // the raw weight "jumps around at random" even when nothing moved. A single
    // bad sample can't move a median, but a real brush return lasts many seconds
    // and pulls the whole window up — so we score against the median, not the raw
    // reading. The window is reset on each lift.
    static const int WIN = 5;
    float weightWin[WIN] = {0};
    int winCount = 0;
    int winIdx = 0;

    // Push a sample and return the median of what's collected so far.
    float pushMedian(float w) {
        weightWin[winIdx] = w;
        winIdx = (winIdx + 1) % WIN;
        if (winCount < WIN) winCount++;
        float tmp[WIN];
        for (int i = 0; i < winCount; i++) tmp[i] = weightWin[i];
        for (int i = 1; i < winCount; i++) {   // insertion sort
            float v = tmp[i]; int j = i - 1;
            while (j >= 0 && tmp[j] > v) { tmp[j + 1] = tmp[j]; j--; }
            tmp[j + 1] = v;
        }
        return tmp[winCount / 2];
    }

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
                        returnScore = 0;   // fresh return detector for this session
                        winCount = 0; winIdx = 0;   // fresh smoothing window
                        resetSessionLog();
                        currentSession.startTimeMs = millis();
                        currentState = LIFTED;
                        safeLog("[STATE] HOME -> LIFTED  | session started");
                    }
                } else {
                    liftSince = 0;   // left the band -> restart the timer
                }
                break;

            case LIFTED: {
                // Decide on the MEDIAN of recent reads, not the raw sample, so the
                // random per-read jumps during a session can't flip the score.
                float smoothed = pushMedian(weight);

                // Leaky score: each median at/above the home threshold nudges us
                // toward "brush is back", each one below nudges back down (but not
                // all the way to 0), so one noisy dip can't cancel a real return.
                if (smoothed >= homeThreshold) {
                    if (returnScore < RETURN_SCORE_NEEDED) returnScore++;
                } else if (returnScore > 0) {
                    returnScore--;
                }

                // DIAGNOSTIC (throttled ~700 ms): raw shows the noisy live sample,
                // med is what we actually decide on, need>= is the target, score is
                // how close we are to ending. Also logs the State task's remaining
                // stack to confirm it isn't RAM-starved.
                if (now - lastLiftedLog >= 700) {
                    lastLiftedLog = now;
                    safeLogf("[STATE] LIFTED raw=%.0f med=%.0f need>=%.0f score=%d/%d | stack free=%uB",
                             weight, smoothed, homeThreshold, returnScore, RETURN_SCORE_NEEDED,
                             (unsigned)(uxTaskGetStackHighWaterMark(NULL) * sizeof(StackType_t)));
                }

                if (returnScore >= RETURN_SCORE_NEEDED) {
                    returnScore = 0;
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
            }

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
