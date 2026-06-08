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
    float lastValid = 0.0f;   // fallback only when the chip yields no reads at all

    // True 24-bit signed rail. A disconnected / over-ranged cell pins here; such a
    // read is garbage. It MUST be rejected, not averaged — that was the source of
    // the "add the toothbrush and the weight reads a huge negative" bug: one
    // railed sample dragged get_units(3)'s MEAN to a wild value. We drop railed
    // reads and take the MEDIAN of the rest so no single bad read can move it.
    static const long kRawMax =  8388607L;
    static const long kRawMin = -8388608L;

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
        // BLOCKING + rail-rejecting + MEDIAN. Three properties, each fixing a real
        // bug we hit:
        //   - blocking (wait_ready_timeout): always wait for FRESH samples instead
        //     of returning a cached value — the cached path drifted toward 0 under
        //     the multi-task load.
        //   - rail-rejecting: drop reads at the 24-bit rail (over-range / glitch /
        //     disconnect) so garbage never reaches the result.
        //   - median (not mean): one surviving outlier can't pull the value the way
        //     get_units(3)'s average did (the huge-negative full-slot reading).
        const long offset = scale.get_offset();
        long vals[5];
        int n = 0;
        for (int i = 0; i < 5; i++) {
            if (!scale.wait_ready_timeout(200)) break;   // no fresh sample in 200ms
            long raw = scale.read();
            if (raw >= kRawMax || raw <= kRawMin) continue;   // railed → drop
            vals[n++] = raw;
        }

        if (n == 0) return lastValid;   // chip gave nothing usable — keep last good

        // Insertion sort the tiny buffer, then take the middle (median) sample.
        for (int i = 1; i < n; i++) {
            long v = vals[i];
            int j = i - 1;
            while (j >= 0 && vals[j] > v) { vals[j + 1] = vals[j]; j--; }
            vals[j + 1] = v;
        }
        long med = vals[n / 2];

        const float cal = (calibration_factor != 0.0f) ? calibration_factor : 1.0f;
        float w = (float)(med - offset) / cal;
        if (isnan(w) || isinf(w)) return lastValid;

        lastValid = w;
        return w;
    }
};

#endif // LOAD_CELL_H
