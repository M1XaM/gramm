#ifndef MOCK_LOAD_CELL_H
#define MOCK_LOAD_CELL_H

#include "../../drivers/interfaces/load_cell_interface.h"
#include <Arduino.h>

class MockLoadCell : public ILoadCell {
public:
    void init() override {
        Serial.println("[MOCK] Load Cell Initialized");
    }
    void tare() override {
        Serial.println("[MOCK] Load Cell Tared");
    }
    float getWeight() override {
        // Return a slightly fluctuating value around 10.5 grams
        return 10.5 + (random(-10, 10) / 100.0);
    }
};

#endif // MOCK_LOAD_CELL_H
