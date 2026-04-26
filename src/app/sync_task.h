#ifndef SYNC_TASK_H
#define SYNC_TASK_H

#include <Arduino.h>
#include "state_machine.h"
#include "session_log.h"
#include "logger.h"

class SyncTask {
public:
    SyncTask() {}

    void update() {
        // Wait until the brush is back at HOME and there's a finalized session
        if (currentState == HOME && currentSession.ready) {
            safeLogf("[SYNC] Uploading session: duration=%lums, brushing=%us (stub)",
                     currentSession.durationMs, currentSession.brushingSeconds);
            // TODO: BLE init / connect
            // TODO: serialize SessionLog and push over BLE to phone
            currentSession.ready = false;
        }
    }
};

#endif // SYNC_TASK_H
