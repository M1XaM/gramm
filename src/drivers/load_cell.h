#ifndef LOAD_CELL_H
#define LOAD_CELL_H

#include <Arduino.h>
#include <HX711.h>
#include "interfaces/load_cell_interface.h"

class LoadCell : public ILoadCell {
private:
    HX711 scale;
    uint8_t dt_pin;
    uint8_t sck_pin;
    float calibration_factor;

public:
    LoadCell(uint8_t dt, uint8_t sck, float cal = 1.0) 
        : dt_pin(dt), sck_pin(sck), calibration_factor(cal) {}

    void init() override {
        scale.begin(dt_pin, sck_pin);
        scale.set_scale(calibration_factor);
        tare();
    }

    void tare() override {
        scale.tare();
    }

    float getWeight() override {
        // Returns the average of 3 readings
        return scale.get_units(3);
    }
};

#endif // LOAD_CELL_H