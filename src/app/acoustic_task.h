#ifndef ACOUSTIC_TASK_H
#define ACOUSTIC_TASK_H

#include <Arduino.h>
#include "../drivers/interfaces/mic_interface.h"
#include "state_machine.h"
#include "logger.h"

class AcousticTask {
private:
    IMic* mic;
    bool active = false;

public:
    AcousticTask(IMic* mic) : mic(mic) {}

    void update() {
        if (currentState != LIFTED) {
            if (active) {
                safeLog("[ACOUSTIC] Stopping analysis");
                active = false;
            }
            return;
        }

        if (!active) {
            safeLog("[ACOUSTIC] Starting analysis");
            active = true;
        }

        // TODO: read audio samples from mic
        // TODO: run TinyML model on samples
        // TODO: increment brushing-seconds counter
        // TODO: every 30s of brushing, signal LED feedback for 5s
    }
};

#endif // ACOUSTIC_TASK_H
