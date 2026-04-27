#ifndef SESSION_LOG_H
#define SESSION_LOG_H

#include <Arduino.h>

struct SessionLog {
    unsigned long startTimeMs;
    unsigned long endTimeMs;
    unsigned long durationMs;
    uint32_t brushingSeconds;
    bool ready;
};

// StateMachine writes start/end fields and toggles `ready`.
// AcousticTask writes brushingSeconds during LIFTED.
// SyncTask reads when `ready == true`, then clears it.
extern SessionLog currentSession;

inline void resetSessionLog() {
    currentSession.startTimeMs = 0;
    currentSession.endTimeMs = 0;
    currentSession.durationMs = 0;
    currentSession.brushingSeconds = 0;
    currentSession.ready = false;
}

#endif // SESSION_LOG_H
