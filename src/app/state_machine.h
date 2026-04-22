#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <Arduino.h>
#include "../drivers/interfaces/load_cell_interface.h"
#include "../config.h"

enum BrushState {
    HOME,
    LIFTED,
    FINISHED
};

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

        switch (currentState) {
            case HOME:
                if (weight < LIFT_THRESHOLD_GRAMS) {
                    currentState = LIFTED;
                    Serial.println("[STATE] HOME -> LIFTED");
                }
                break;

            case LIFTED:
                if (weight >= LIFT_THRESHOLD_GRAMS) {
                    currentState = FINISHED;
                    finishedAt = millis();
                    Serial.println("[STATE] LIFTED -> FINISHED");
                }
                break;

            case FINISHED:
                if (millis() - finishedAt >= FINISHED_HOLD_MS) {
                    Serial.println("[STATE] Session ended. FINISHED -> HOME");
                    currentState = HOME;
                }
                break;
        }
    }
};

#endif // STATE_MACHINE_H
