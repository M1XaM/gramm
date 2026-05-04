#ifndef SYNC_TASK_H
#define SYNC_TASK_H

#include <Arduino.h>
#include "state_machine.h"
#include "session_log.h"
#include "logger.h"
#include "session_storage.h"
#include "ble_task.h"

class SyncTask {
public:
    SyncTask() {}

    void update() {
        // Wait until the brush is back at HOME and there's a finalized session
        if (currentState == HOME && currentSession.ready) {
            safeLogf("[SYNC] Session done: duration=%lums, brushing=%us",
                     currentSession.durationMs, currentSession.brushingSeconds);
            
            // Save to internal storage
            sessionStorage.addSession(currentSession.durationMs / 1000, currentSession.brushingSeconds);
            
            // Push over BLE if connected
            if (isBleConnected) {
                bleTask.pushSessions();
            }

            currentSession.ready = false;
        }
    }
};

#endif // SYNC_TASK_H
