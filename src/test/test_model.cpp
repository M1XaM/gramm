#include <Arduino.h>
#include "../drivers/mic.h"

// Include the new TFLite headers
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "../model/model_data.h"

Mic mic(16000); 

// Pre-allocated static buffers to avoid RAM fragmentation
static const size_t BUFFER_SIZE = 4000; // 250ms @ 16kHz
static const size_t HOP_SIZE = 4000;    // 250ms hop (no overlap for exactly 0.25-sec periods)

// Move this large audio buffer to the heap as well to free up global BSS memory!
int16_t* audioBuffer; 

size_t bufferIdx = 0;

int consecutiveBrushing = 0;
const float BRUSHING_THRESHOLD = 0.6f;
int globalSecondsCounter = 0;

// TFLite Globals
tflite::ErrorReporter* error_reporter = nullptr;
const tflite::Model* tflite_model = nullptr;
tflite::MicroInterpreter* interpreter = nullptr;
TfLiteTensor* input = nullptr;
TfLiteTensor* output = nullptr;

constexpr int kTensorArenaSize = 90 * 1024; // 90KB to cover the 128KB requested
uint8_t *tensor_arena;

void setup() {
    Serial.begin(115200);
    mic.init();
    
    // Dynamically allocate the arena from heap so it can take all available memory
    tensor_arena = (uint8_t *)heap_caps_malloc(kTensorArenaSize, MALLOC_CAP_8BIT);
    if (!tensor_arena) {
        Serial.println("Fatal: Failed to allocate tensor arena!");
        return;
    }

    // Allocate the 32KB audio buffer dynamically from internal memory space
    audioBuffer = (int16_t*) heap_caps_malloc(BUFFER_SIZE * sizeof(int16_t), MALLOC_CAP_8BIT);
    if (!audioBuffer) {
        Serial.println("Fatal: Failed to allocate audio buffer!");
        return;
    }

    static tflite::MicroErrorReporter micro_error_reporter;
    error_reporter = &micro_error_reporter;

    tflite_model = tflite::GetModel(src_model_audio_tflite);
    if (tflite_model->version() != TFLITE_SCHEMA_VERSION) {
        Serial.println("Model version mismatch!");
        return;
    }

    static tflite::AllOpsResolver resolver;
    static tflite::MicroInterpreter static_interpreter(
        tflite_model, resolver, tensor_arena, kTensorArenaSize, error_reporter);
    interpreter = &static_interpreter;

    if (interpreter->AllocateTensors() != kTfLiteOk) {
        Serial.println("AllocateTensors() failed");
        return;
    }

    // Safety check BEFORE accessing input to stop Guru Meditation Error
    input = interpreter->input(0);
    if (!input) {
        Serial.println("Failed to get input tensor!");
        return;
    }
    
    output = interpreter->output(0);
    
    Serial.println("TFLite Model Init Ready. 1D CNN Version!");
}

void loop() {
    // Basic polling mock
    // Check if initialization succeeded before trying to fill buffer/run network
    if (!input) {
        delay(1000);
        return;
    }
    while (bufferIdx < BUFFER_SIZE) {
        audioBuffer[bufferIdx++] = static_cast<int16_t>(mic.readSample()); 
    }

    if (bufferIdx >= BUFFER_SIZE) {
        
        // 1. Find max abs value for normalization (matching Python code)
        float max_val = 0.0f;
        for (size_t i = 0; i < BUFFER_SIZE; i++) {
            float val = abs((float)audioBuffer[i]);
            if (val > max_val) {
                max_val = val;
            }
        }
        
        // 2. Normalize and Quantize into INT8 TFLite Input Tensor
        for (size_t i = 0; i < BUFFER_SIZE; i++) {
            float normalized_val = (float)audioBuffer[i] / (max_val + 1e-8f);
            
            // Quantize: (real_value / scale) + zero_point
            int8_t quantized_val = (int8_t)(normalized_val / input->params.scale + input->params.zero_point);
            input->data.int8[i] = quantized_val;
        }

        // 3. RUN TFLITE INFERENCE
        if (interpreter->Invoke() != kTfLiteOk) {
            Serial.println("Invoke failed");
        } else {
            // De-quantize INT8 back to Float
            float prob_bg = (output->data.int8[0] - output->params.zero_point) * output->params.scale;
            float prob_brush = (output->data.int8[1] - output->params.zero_point) * output->params.scale;
            
            if (prob_brush > BRUSHING_THRESHOLD) {
                consecutiveBrushing++;
                // Since we are reading 0.5-second periods, 
                // every 2 positive predictions = 1 second of brushing.
                if (consecutiveBrushing >= 2) {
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
        }
        
        // Reset buffer index to exactly read the next 1 second of audio
        bufferIdx = 0;
    }
    
    delay(1); 
}
