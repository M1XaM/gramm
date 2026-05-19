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
        return random(-32768, 32767);
    }
    size_t readChunk(char* buffer, size_t size) override {
        int16_t* samples = (int16_t*)buffer;
        size_t count = size / sizeof(int16_t);
        for (size_t i = 0; i < count; i++) samples[i] = (int16_t)random(-32768, 32767);
        return size;
    }
};

#endif // MOCK_MIC_H
