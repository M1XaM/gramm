#ifndef ACOUSTIC_TASK_H
#define ACOUSTIC_TASK_H

#include <Arduino.h>
#include "../drivers/interfaces/mic_interface.h"
#include "state_machine.h"
#include "logger.h"
#include "audio_buffers.h"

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
    bool windowPrimed = false;        // true once `window` holds a full 250 ms frame

    // FLOW: "each 6 positive sections results in one additional second of
    // brushed teeth." We count positive 250 ms windows; every 6 → +1 second.
    int positiveSections = 0;
    static const int SECTIONS_PER_BRUSH_SECOND = 6;
    const float BRUSHING_THRESHOLD = 0.6f;
    unsigned long lastProbLog = 0;    // throttle for the live probability log

    tflite::ErrorReporter* error_reporter = nullptr;
    const tflite::Model* tflite_model = nullptr;
    tflite::MicroInterpreter* interpreter = nullptr; // heap-allocated, not static
    TfLiteTensor* input = nullptr;
    TfLiteTensor* output = nullptr;

    // The model is a Conv1D classifier over the RAW WAVEFORM (input [1, 4000, 1],
    // INT8) — NOT MFCC features. The single pre-processing step, which must match
    // training exactly (see src/model/sound_classifier_fixed.ipynb), is per-chunk
    // peak normalization: `chunk / (max(|chunk|) + 1e-8)`. Output is a 2-class
    // softmax ([background, brushing]); we return the dequantized brushing prob.
    float runModelInference(int16_t* rawAudio, size_t length) {
        if (!interpreter || !input) return 0.0f;

        // Per-chunk peak normalization (scale-invariant, so int16 vs float domain
        // doesn't matter — matches librosa's [-1, 1] floats in training).
        float max_val = 0.0f;
        for (size_t i = 0; i < length; i++) {
            float val = fabsf((float)rawAudio[i]);
            if (val > max_val) max_val = val;
        }

        const float invScale = 1.0f / input->params.scale;
        for (size_t i = 0; i < length; i++) {
            float normalized_val = (float)rawAudio[i] / (max_val + 1e-8f);
            // Round (TFLite quantizes with round-to-nearest) and clamp to int8 —
            // truncating + no clamp was biasing the input and could wrap on peaks.
            int32_t q = lroundf(normalized_val * invScale) + input->params.zero_point;
            if (q < -128) q = -128;
            else if (q > 127) q = 127;
            input->data.int8[i] = (int8_t)q;
        }

        if (interpreter->Invoke() != kTfLiteOk) {
            safeLog("[ACOUSTIC] Invoke failed");
            return 0.0f;
        }

        return (output->data.int8[1] - output->params.zero_point) * output->params.scale;
    }

    // Allocate the model arena + both audio buffers, then build the interpreter
    // over the arena. Allocation is LAZY (here, on entering LIFTED) rather than at
    // boot so the heap stays free for BLE while idle. Crucially we tear the BLE
    // stack down FIRST: the ESP32 heap can't compact live allocations, so freeing
    // Bluedroid is the only way to coalesce the fragmented runtime heap into one
    // contiguous block big enough for the ~94 KB arena + buffers. BLE is brought
    // back in unloadModel() on return to HOME. The phone is disconnected for the
    // brushing session (its only BLE use then is the live mic notify).
    bool loadModel() {
        // Free the BLE stack so its blocks coalesce — without this the arena
        // allocation fails with "no contiguous block this large".
        bleTask.tearDown();
        safeLogf("[ACOUSTIC] LOAD: BLE down, allocating arena (%u B) + audio buffers | free %u B | max block %u B",
                 (unsigned)TENSOR_ARENA_BYTES, ESP.getFreeHeap(), ESP.getMaxAllocHeap());
        if (!audioBuffers.reserve()) {
            safeLog("[ACOUSTIC] Buffer reservation failed — model cannot load");
            bleTask.bringUp();   // never strand the device with BLE down
            return false;
        }

        static tflite::MicroErrorReporter micro_error_reporter;
        error_reporter = &micro_error_reporter;

        tflite_model = tflite::GetModel(src_model_audio_tflite);
        if (tflite_model->version() != TFLITE_SCHEMA_VERSION) {
            safeLog("[ACOUSTIC] Model schema version mismatch");
            audioBuffers.release();
            bleTask.bringUp();
            return false;
        }

        static tflite::AllOpsResolver resolver;
        interpreter = new tflite::MicroInterpreter(
            tflite_model, resolver, audioBuffers.tensorArena, TENSOR_ARENA_BYTES, error_reporter);

        if (interpreter->AllocateTensors() != kTfLiteOk) {
            logHeapRequest("Model tensors (AllocateTensors)", TENSOR_ARENA_BYTES, false,
                           "arena too small for model graph");
            delete interpreter; interpreter = nullptr;
            audioBuffers.release();
            bleTask.bringUp();
            return false;
        }

        input  = interpreter->input(0);
        output = interpreter->output(0);
        safeLogf("[ACOUSTIC] LOAD complete: model + arena resident (arena used %u / %u B) | free %u B",
                 interpreter->arena_used_bytes(), (unsigned)TENSOR_ARENA_BYTES, ESP.getFreeHeap());
        return true;
    }

    // Tear down the interpreter, free the arena + audio buffers, then bring the
    // BLE stack back up so the phone reconnects and the just-finished session can
    // sync once we are back in HOME.
    void unloadModel() {
        safeLogf("[ACOUSTIC] UNLOAD: freeing model arena (%u B) + audio buffers | free %u B",
                 (unsigned)TENSOR_ARENA_BYTES, ESP.getFreeHeap());
        if (interpreter) { delete interpreter; interpreter = nullptr; }
        input = nullptr; output = nullptr;
        windowPrimed = false;
        audioBuffers.release();
        // Heap is contiguous again — restore BLE so the phone can reconnect/sync.
        bleTask.bringUp();
        safeLogf("[ACOUSTIC] UNLOAD complete: arena + buffers freed, BLE back up | free %u B",
                 ESP.getFreeHeap());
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
                positiveSections = 0;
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
            positiveSections = 0;
            windowPrimed = false;
        }

        // Prime the window with a full 250 ms frame the first time, then slide
        // it forward one 125 ms hop per step (50% overlap between frames).
        if (!windowPrimed) {
            size_t want = AUDIO_WINDOW_SAMPLES * sizeof(int16_t);
            size_t got = mic->readChunk((char*)audioBuffers.window, want);
            if (got < want) return;                 // partial DMA read — retry
            windowPrimed = true;
        } else {
            // Shift the older half down, capture a fresh hop into the second
            // audio buffer, then append it to the tail of the window.
            memmove(audioBuffers.window,
                    audioBuffers.window + AUDIO_HOP_SAMPLES,
                    (AUDIO_WINDOW_SAMPLES - AUDIO_HOP_SAMPLES) * sizeof(int16_t));

            size_t want = AUDIO_HOP_SAMPLES * sizeof(int16_t);
            size_t got = mic->readChunk((char*)audioBuffers.capture, want);
            if (got < want) { windowPrimed = false; return; } // re-prime on short read

            memcpy(audioBuffers.window + (AUDIO_WINDOW_SAMPLES - AUDIO_HOP_SAMPLES),
                   audioBuffers.capture, want);
        }

        float probability = runModelInference(audioBuffers.window, AUDIO_WINDOW_SAMPLES);

        float clamped = probability < 0.0f ? 0.0f : (probability > 1.0f ? 1.0f : probability);
        bleTask.notifyMic((uint8_t)(clamped * 100.0f));

        // Live probability log (throttled to ~1 Hz) so you can SEE the model
        // react to sound: it should sit low in silence and rise while brushing.
        unsigned long now = millis();
        if (now - lastProbLog >= 1000) {
            lastProbLog = now;
            safeLogf("[ACOUSTIC] brushing prob=%d%% (%s) | total brushing time: %us",
                     (int)(clamped * 100.0f),
                     probability > BRUSHING_THRESHOLD ? "BRUSHING" : "quiet",
                     currentSession.brushingSeconds);
        }

        if (probability > BRUSHING_THRESHOLD) {
            positiveSections++;
            if (positiveSections >= SECTIONS_PER_BRUSH_SECOND) {
                currentSession.brushingSeconds++;
                positiveSections = 0;
                safeLogf("[ACOUSTIC] Total brushing time: %us / %us goal",
                         currentSession.brushingSeconds, (unsigned)BRUSHING_GOAL_SECONDS);
            }
        }
    }
};

#endif // ACOUSTIC_TASK_H
