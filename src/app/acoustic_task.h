#ifndef ACOUSTIC_TASK_H
#define ACOUSTIC_TASK_H

#include <Arduino.h>
#include "../drivers/interfaces/mic_interface.h"
#include "state_machine.h"
#include "logger.h"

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

    static const size_t BUFFER_SIZE = 8000; // 500ms at 16kHz, non-overlapping

    // All large buffers are nullptr until LIFTED — lazy allocation frees 106 KB
    // of heap in HOME state so BLE advertising has room to operate.
    int16_t* audioBuffer = nullptr;
    uint8_t* tensor_arena = nullptr;

    tflite::ErrorReporter* error_reporter = nullptr;
    const tflite::Model* tflite_model = nullptr;
    tflite::MicroInterpreter* interpreter = nullptr; // heap-allocated, not static
    TfLiteTensor* input = nullptr;
    TfLiteTensor* output = nullptr;

    // Feature extraction pipeline (must match Python torchaudio):
    // 1. Normalize: waveform / max(abs)
    // 2. MFCC: sample_rate=16000, n_mfcc=20, n_fft=512, hop_length=160, n_mels=64, center=False
    // 3. Compute Deltas + Delta-Deltas
    // 4. Concatenate [mfcc, delta, delta2] into a 60-feature vector per time frame
    void extractFeatures(float* inputFeatures, int16_t* rawAudio, size_t length) {
        (void)inputFeatures; (void)rawAudio; (void)length;
        // TODO: implement STFT → Mel filterbank → Log → DCT → Deltas
    }

    float runModelInference(int16_t* rawAudio, size_t length) {
        if (!interpreter || !input) return 0.0f;

        float max_val = 0.0f;
        for (size_t i = 0; i < length; i++) {
            float val = abs((float)rawAudio[i]);
            if (val > max_val) max_val = val;
        }

        for (size_t i = 0; i < length; i++) {
            float normalized_val = (float)rawAudio[i] / (max_val + 1e-8f);
            int8_t quantized_val = (int8_t)(normalized_val / input->params.scale + input->params.zero_point);
            input->data.int8[i] = quantized_val;
        }

        if (interpreter->Invoke() != kTfLiteOk) {
            safeLog("[ACOUSTIC] Invoke failed");
            return 0.0f;
        }

        return (output->data.int8[1] - output->params.zero_point) * output->params.scale;
    }

    bool loadModel() {
        constexpr size_t kArenaSize = 80 * 1024;

        tensor_arena = (uint8_t*)heap_caps_malloc(kArenaSize, MALLOC_CAP_8BIT);
        if (!tensor_arena) {
            safeLog("[ACOUSTIC] Fatal: tensor arena alloc failed");
            logMemStats();
            return false;
        }

        audioBuffer = (int16_t*)heap_caps_malloc(BUFFER_SIZE * sizeof(int16_t), MALLOC_CAP_8BIT);
        if (!audioBuffer) {
            safeLog("[ACOUSTIC] Fatal: audio buffer alloc failed");
            free(tensor_arena); tensor_arena = nullptr;
            return false;
        }

        static tflite::MicroErrorReporter micro_error_reporter;
        error_reporter = &micro_error_reporter;

        tflite_model = tflite::GetModel(src_model_audio_tflite);
        if (tflite_model->version() != TFLITE_SCHEMA_VERSION) {
            safeLog("[ACOUSTIC] Model schema version mismatch");
            free(tensor_arena); tensor_arena = nullptr;
            free(audioBuffer); audioBuffer = nullptr;
            return false;
        }

        static tflite::AllOpsResolver resolver;
        interpreter = new tflite::MicroInterpreter(
            tflite_model, resolver, tensor_arena, kArenaSize, error_reporter);

        if (interpreter->AllocateTensors() != kTfLiteOk) {
            safeLog("[ACOUSTIC] AllocateTensors() failed — arena may be too small");
            delete interpreter; interpreter = nullptr;
            free(tensor_arena); tensor_arena = nullptr;
            free(audioBuffer); audioBuffer = nullptr;
            return false;
        }

        input  = interpreter->input(0);
        output = interpreter->output(0);
        safeLogf("[ACOUSTIC] Model ready. Arena used: %u / %u B",
                 interpreter->arena_used_bytes(), (unsigned)kArenaSize);
        return true;
    }

    void unloadModel() {
        if (interpreter) { delete interpreter; interpreter = nullptr; }
        if (tensor_arena) { free(tensor_arena); tensor_arena = nullptr; }
        if (audioBuffer)  { free(audioBuffer);  audioBuffer  = nullptr; }
        input = nullptr; output = nullptr;
        safeLog("[ACOUSTIC] Model unloaded");
        logMemStats();
    }

public:
    AcousticTask(IMic* mic) : mic(mic) {}

    void update() {
        if (currentState != LIFTED) {
            if (active) {
                safeLog("[ACOUSTIC] Stopping analysis");
                unloadModel();
                active = false;
                consecutiveBrushings = 0;
            }
            return;
        }

        if (!active) {
            safeLog("[ACOUSTIC] Starting analysis");
            logMemStats();
            if (!loadModel()) {
                safeLog("[ACOUSTIC] Model load failed — will retry in 5s");
                vTaskDelay(pdMS_TO_TICKS(5000));
                return;
            }
            active = true;
            lastMicReadTime = millis();
        }

        // Read a full 500ms chunk via DMA — blocks until buffer is filled
        size_t bytesRead = mic->readChunk((char*)audioBuffer, BUFFER_SIZE * sizeof(int16_t));
        if (bytesRead < BUFFER_SIZE * sizeof(int16_t)) return; // partial read, skip frame

        float probability = runModelInference(audioBuffer, BUFFER_SIZE);

        float clamped = probability < 0.0f ? 0.0f : (probability > 1.0f ? 1.0f : probability);
        bleTask.notifyMic((uint8_t)(clamped * 100.0f));

        if (probability > BRUSHING_THRESHOLD) {
            consecutiveBrushings++;
            // 2 consecutive 500ms hits = 1 second of brushing
            if (consecutiveBrushings >= 2) {
                currentSession.brushingSeconds++;
                consecutiveBrushings = 0;
                safeLog("[ACOUSTIC] +1s to Session Brushing Time");
            }
        } else {
            consecutiveBrushings = 0;
        }
    }
};

#endif // ACOUSTIC_TASK_H
