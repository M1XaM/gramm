#ifndef ACOUSTIC_TASK_H
#define ACOUSTIC_TASK_H

#include <Arduino.h>
#include "../drivers/interfaces/mic_interface.h"
#include "state_machine.h"
#include "logger.h"

// TFLite micro headers mock / assumed
#include "session_log.h"

#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "../model/model_data.h"

class AcousticTask {
private:
    IMic* mic;
    bool active = false;
    unsigned long lastMicReadTime = 0;

    int consecutiveBrushings = 0;
    const float BRUSHING_THRESHOLD = 0.6f;

    static const size_t BUFFER_SIZE = 8000; // 500ms at 16kHz
    static const size_t HOP_SIZE = 8000;    // No overlap for simpler time tracking

    int16_t* audioBuffer; 
    uint8_t* tensor_arena;  

    size_t bufferIdx = 0;

    tflite::ErrorReporter* error_reporter = nullptr;
    const tflite::Model* tflite_model = nullptr;
    tflite::MicroInterpreter* interpreter = nullptr;
    TfLiteTensor* input = nullptr;
    TfLiteTensor* output = nullptr;

    // Feature extraction mock (Requires DSP library such as esp-dsp or kiss_fft)
    // Pipeline must match Python torchaudio exactly:
    // 1. Normalize: waveform / max(abs)
    // 2. MFCC: sample_rate=16000, n_mfcc=20, n_fft=512, hop_length=160, n_mels=64, center=False
    // 3. Compute Deltas
    // 4. Compute Delta-Deltas
    // 5. Concatenate [mfcc, delta, delta2] into a 60-feature vector per time frame
    void extractFeatures(float* inputFeatures, int16_t* rawAudio, size_t length) {
        (void)inputFeatures;
        (void)rawAudio;
        (void)length;
        // Steps to implement in C/C++:
        // float float_audio[BUFFER_SIZE];
        // float max_val = 0;
        // for(int i=0; i<length; i++) {
        //     float_audio[i] = rawAudio[i];
        //     if(abs(float_audio[i]) > max_val) max_val = abs(float_audio[i]);
        // }
        // for(int i=0; i<length; i++) float_audio[i] /= (max_val + 1e-8);
        
        // ... (STFT, Mel Filterbank, Log, DCT, Deltas calculation)
    }

    // Model inference
    float runModelInference(int16_t* rawAudio, size_t length) {
        if (!interpreter || !input) return 0.0f;

        // 1. Find max abs value for normalization
        float max_val = 0.0f;
        for (size_t i = 0; i < length; i++) {
            float val = abs((float)rawAudio[i]);
            if (val > max_val) {
                max_val = val;
            }
        }

        // 2. Normalize and Quantize into INT8 TFLite Input Tensor
        for (size_t i = 0; i < length; i++) {
            float normalized_val = (float)rawAudio[i] / (max_val + 1e-8f);
            
            // Quantize: (real_value / scale) + zero_point
            int8_t quantized_val = (int8_t)(normalized_val / input->params.scale + input->params.zero_point);
            input->data.int8[i] = quantized_val;
        }

        // 3. RUN TFLITE INFERENCE
        if (interpreter->Invoke() != kTfLiteOk) {
            safeLog("Invoke failed");
            return 0.0f;
        }

        // 4. De-quantize INT8 back to Float
        float prob_brush = (output->data.int8[1] - output->params.zero_point) * output->params.scale;

        // Return brushing probability value from index 1 
        return prob_brush;
    }

public:
    AcousticTask(IMic* mic) : mic(mic) {
        initModel();
    }

    void initModel() {
        constexpr int kTensorArenaSize = 90 * 1024; // 90KB to cover the 128KB requested
        tensor_arena = (uint8_t *)heap_caps_malloc(kTensorArenaSize, MALLOC_CAP_8BIT);
        if (!tensor_arena) {
            safeLog("Fatal: Failed to allocate tensor arena!");
            return;
        }

        audioBuffer = (int16_t*) heap_caps_malloc(BUFFER_SIZE * sizeof(int16_t), MALLOC_CAP_8BIT);
        if (!audioBuffer) {
            safeLog("Fatal: Failed to allocate audio buffer!");
            return;
        }

        static tflite::MicroErrorReporter micro_error_reporter;
        error_reporter = &micro_error_reporter;

        tflite_model = tflite::GetModel(src_model_audio_tflite);
        if (tflite_model->version() != TFLITE_SCHEMA_VERSION) {
            safeLog("Model version mismatch!");
            return;
        }

        static tflite::AllOpsResolver resolver;
        static tflite::MicroInterpreter static_interpreter(
            tflite_model, resolver, tensor_arena, kTensorArenaSize, error_reporter);
        interpreter = &static_interpreter;

        if (interpreter->AllocateTensors() != kTfLiteOk) {
            safeLog("AllocateTensors() failed");
            return;
        }

        input = interpreter->input(0);
        output = interpreter->output(0);
        safeLog("TFLite Model Init Ready.");
    }

    void update() {
        if (currentState != LIFTED) {
            if (active) {
                safeLog("[ACOUSTIC] Stopping analysis");
                active = false;
                consecutiveBrushings = 0;
                bufferIdx = 0;
            }
            return;
        }

        if (!active) {
            safeLog("[ACOUSTIC] Starting analysis");
            active = true;
            bufferIdx = 0;
            lastMicReadTime = millis();
        }

        // 1. Read audio chunks
        // This will block until the buffer is filled, depending on the mic's readSample implementation
        while (bufferIdx < BUFFER_SIZE) {
            audioBuffer[bufferIdx++] = static_cast<int16_t>(mic->readSample());
        }

        // 2. Use model.tflite to analyze chunk
        if (bufferIdx >= BUFFER_SIZE) {
            float probability = runModelInference(audioBuffer, BUFFER_SIZE);

            float clamped = probability < 0.0f ? 0.0f : (probability > 1.0f ? 1.0f : probability);
            bleTask.notifyMic((uint8_t)(clamped * 100.0f));

            if (probability > BRUSHING_THRESHOLD) {
                consecutiveBrushings++;
                // 3. Increase counter over time
                // Since we read exactly 0.5s chunks, 2 consecutive hits = 1 second.
                if (consecutiveBrushings >= 2) {
                    currentSession.brushingSeconds++;
                    consecutiveBrushings = 0; // Reset after counting
                    safeLog("[ACOUSTIC] +1s to Session Brushing Time");
                }
            } else {
                consecutiveBrushings = 0;
            }

            // Reset index since we use non-overlapping 0.5s chunks
            bufferIdx = 0;
        }
    }
};

#endif // ACOUSTIC_TASK_H
