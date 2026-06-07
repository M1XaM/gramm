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
    float lastValid = 0.0f;   // last accepted reading, reused when a read is bad

    // The HX711 is a 24-bit ADC: valid raw codes live in [-8388608, 8388607]. A
    // disconnected / unsettled cell rails to the extreme codes (this is the
    // source of the stuck "-8509245" reading). Anything at/near the rail is
    // garbage and must be rejected, not fed into calibration or the state machine.
    static const long kRawRail = 8000000;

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
        // Don't block the state-machine tick if the chip isn't ready (flaky bus /
        // mid-conversion) — reuse the last good value instead.
        if (!scale.is_ready()) return lastValid;

        // Average up to 3 RAW reads, discarding any that hit the 24-bit rail.
        // Validating raw codes (not scaled grams) means garbage is caught
        // regardless of the calibration factor, and one bad read in the batch
        // can't drag a good average to a wild value the way get_units(3) did.
        const long offset = scale.get_offset();
        double sum = 0.0;
        int n = 0;
        for (int i = 0; i < 3; i++) {
            if (!scale.is_ready()) break;
            long raw = scale.read();
            if (labs(raw) >= kRawRail) continue;   // railed → garbage, skip
            sum += (double)(raw - offset);
            n++;
        }

        if (n == 0) return lastValid;              // every read was garbage

        const float cal = (calibration_factor != 0.0f) ? calibration_factor : 1.0f;
        float w = (float)(sum / n) / cal;          // same scaling as get_units()
        if (isnan(w) || isinf(w)) return lastValid;

        lastValid = w;
        return w;
    }
};

#endif // LOAD_CELL_H