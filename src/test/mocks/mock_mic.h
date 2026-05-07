#ifndef MOCK_MIC_H
#define MOCK_MIC_H

#include "../../drivers/interfaces/mic_interface.h"
#include <Arduino.h>

class MockMic : public IMic {
public:
    void init() override {
        Serial.println("[MOCK] Microphone Initialized");
    }
    int readSample() override {
        // Return a sine wave or random noise
        return random(-32768, 32767);
    }
};

#endif // MOCK_MIC_H
