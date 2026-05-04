#ifndef ACOUSTIC_TASK_H
#define ACOUSTIC_TASK_H

#include <Arduino.h>
#include "../drivers/interfaces/mic_interface.h"
#include "state_machine.h"
#include "logger.h"

// TFLite micro headers mock / assumed
#include "session_log.h"

class AcousticTask {
private:
    IMic* mic;
    bool active = false;
    unsigned long lastPredictionTime = 0;

    // mock model output
    bool runModelInference(int* buffer, size_t length) {
        // Here we would invoke TFLite
        // e.g. interpreter->Invoke();
        // Return dummy positive for demonstration
        return true; 
    }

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
            lastPredictionTime = millis();
        }

        // 1. Read audio chunks
        // This is a minimal mock for reading chunk and predicting
        const size_t CHUNK_SIZE = 1024;
        int chunkBuffer[CHUNK_SIZE];
        for (size_t i = 0; i < CHUNK_SIZE; i++) {
            chunkBuffer[i] = mic->readSample();
        }

        // 2. Use model.tflite to analyze chunk
        bool isBrushing = runModelInference(chunkBuffer, CHUNK_SIZE);

        // 3. Increase counter over time
        if (millis() - lastPredictionTime >= 1000) {
            if (isBrushing) {
                currentSession.brushingSeconds++;
            }
            lastPredictionTime = millis();
        }
    }
};

#endif // ACOUSTIC_TASK_H
