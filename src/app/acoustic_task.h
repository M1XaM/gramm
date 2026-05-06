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

    static const size_t BUFFER_SIZE = 4000; // 250ms at 16kHz
    static const size_t HOP_SIZE = 2000;    // 125ms overlap

    // Pre-allocated static buffers to avoid RAM fragmentation (as per FLOW.md)
    int16_t audioBuffer[BUFFER_SIZE]; // 4000 int16_t = 8 kB buffer
    uint8_t tensor_arena[20 * 1024];  // Static buffer for ML Model (~20kB)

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

        // Dummy feature extraction: write raw audio as floats into the input tensor
        for (size_t i = 0; i < input->bytes / sizeof(float); i++) {
            if (i < length) {
                input->data.f[i] = (float)rawAudio[i] / 32768.0f;
            } else {
                input->data.f[i] = 0.0f;
            }
        }

        if (interpreter->Invoke() != kTfLiteOk) {
            safeLog("Invoke failed");
            return 0.0f;
        }

        // Return brushing probability value from index 1 
        return output->data.f[1];
    }

public:
    AcousticTask(IMic* mic) : mic(mic) {
        initModel();
    }

    void initModel() {
        static tflite::MicroErrorReporter micro_error_reporter;
        error_reporter = &micro_error_reporter;

        tflite_model = tflite::GetModel(src_model_audio_tflite);
        if (tflite_model->version() != TFLITE_SCHEMA_VERSION) {
            safeLog("Model version mismatch!");
            return;
        }

        static tflite::AllOpsResolver resolver;
        static tflite::MicroInterpreter static_interpreter(
            tflite_model, resolver, tensor_arena, sizeof(tensor_arena), error_reporter);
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

            if (probability > BRUSHING_THRESHOLD) {
                consecutiveBrushings++;
                // 3. Increase counter over time
                if (consecutiveBrushings >= 6) {
                    currentSession.brushingSeconds++;
                    consecutiveBrushings = 0; // Reset after counting
                    safeLog("[ACOUSTIC] +1s to Session Brushing Time");
                }
            } else {
                consecutiveBrushings = 0;
            }

            // Shift data for 50% overlap
            memmove(audioBuffer, audioBuffer + HOP_SIZE, HOP_SIZE * sizeof(int16_t));
            bufferIdx = HOP_SIZE;
        }
    }
};

#endif // ACOUSTIC_TASK_H
