#include <Arduino.h>
#include "../drivers/mic.h"

// Include the lightweight native C inference!
#include "../model/pure_c_model.h"

Mic mic(16000); 

// Pre-allocated static buffers to avoid RAM fragmentation
static const size_t BUFFER_SIZE = 4000; // 250ms @ 16kHz
static const size_t HOP_SIZE = 2000;    // 125ms overlap
int16_t audioBuffer[BUFFER_SIZE];       // 8 kB audio buffer

size_t bufferIdx = 0;

int consecutiveBrushing = 0;
const float BRUSHING_THRESHOLD = 0.6f;
int globalSecondsCounter = 0;

void setup() {
    Serial.begin(115200);
    mic.init();
    Serial.println("Pure C Model Test Init Ready. PSRAM/TFLite dropped.");
}

void loop() {
    // Basic polling mock
    while (bufferIdx < BUFFER_SIZE) {
        audioBuffer[bufferIdx++] = static_cast<int16_t>(mic.readSample()); 
    }

    if (bufferIdx >= BUFFER_SIZE) {
        
        // Setup input feature array 60x97
        // (Just filling it with mock data based on the mic for testing the logic natively)
        static float features[60][97];
        for (int y = 0; y < 60; y++) {
            for (int x = 0; x < 97; x++) {
                size_t src_idx = (y * 97 + x) % BUFFER_SIZE;
                features[y][x] = (float)audioBuffer[src_idx] / 32768.0f;
            }
        }

        float prob_bg = 0.0f;
        float prob_brush = 0.0f;
        
        // 2. RUN NATIVE C INFERENCE
        run_pure_c_inference(features, &prob_bg, &prob_brush);
        
        if (prob_brush > BRUSHING_THRESHOLD) {
            consecutiveBrushing++;
            if (consecutiveBrushing >= 6) {
                 globalSecondsCounter++;
                 consecutiveBrushing = 0;
            }
        } else {
            consecutiveBrushing = 0;
        }

        Serial.print("Output %: ");
        Serial.print(prob_brush * 100);
        Serial.print(" | Current Brushing Seconds: ");
        Serial.println(globalSecondsCounter);
        
        // Shift data for 50% overlap
        memmove(audioBuffer, audioBuffer + HOP_SIZE, HOP_SIZE * sizeof(int16_t));
        bufferIdx = HOP_SIZE;
    }
    
    delay(1); 
}
