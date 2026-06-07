#ifndef AUDIO_BUFFERS_H
#define AUDIO_BUFFERS_H

#include <Arduino.h>
#include <esp_heap_caps.h>
#include "logger.h"

// ── Audio windowing parameters ───────────────────────────────────────────────
// The acoustic model runs on a 250 ms frame. Consecutive frames overlap by 50%
// (the window advances one HOP of 125 ms each step), so every frame shares half
// its samples with the frame before and the frame after — "each section
// overlapping" in docs/FLOW.md.
static const size_t AUDIO_SAMPLE_RATE    = 16000;
static const size_t AUDIO_WINDOW_SAMPLES = 4000;    // 250 ms @ 16 kHz
static const size_t AUDIO_HOP_SAMPLES    = 2000;    // 125 ms @ 16 kHz (50% overlap)
static const size_t TENSOR_ARENA_BYTES   = 80 * 1024;

// All large, long-lived audio allocations live here. They are reserved LAZILY on
// lift (AcousticTask::loadModel) and freed on return to HOME (unloadModel) —
// keeping HOME heap free for the BLE stack. Crucially, the reservation happens
// AFTER the BLE stack has been torn down (bleTask.tearDown), so its freed blocks
// have coalesced into one large contiguous region and all three allocations fit
// without fragmentation. BLE is brought back up once the buffers are freed.
//
// The two audio buffers are:
//   - window:  the full 250 ms frame handed to the model
//   - capture: the fresh 125 ms hop read from I2S DMA each step, then shifted
//              into the tail of `window`
struct AudioBuffers {
    uint8_t* tensorArena = nullptr;
    int16_t* window      = nullptr;   // AUDIO_WINDOW_SAMPLES
    int16_t* capture     = nullptr;   // AUDIO_HOP_SAMPLES
    bool ready = false;

    // Reserve all three regions. Each is logged via logHeapRequest in the
    // "[HEAP] <Component> require <N>B [granted|refused: ...]" form. If any one
    // fails we roll back the partial set so we never sit on a half-built pool.
    bool reserve() {
        const size_t arenaB   = TENSOR_ARENA_BYTES;
        const size_t windowB  = AUDIO_WINDOW_SAMPLES * sizeof(int16_t);
        const size_t captureB = AUDIO_HOP_SAMPLES * sizeof(int16_t);

        tensorArena = (uint8_t*)heap_caps_malloc(arenaB, MALLOC_CAP_8BIT);
        logHeapRequest("Model tensor arena", arenaB, tensorArena != nullptr,
                       "no contiguous block this large");
        if (!tensorArena) { release(); return false; }

        window = (int16_t*)heap_caps_malloc(windowB, MALLOC_CAP_8BIT);
        logHeapRequest("Audio window buffer", windowB, window != nullptr, "out of heap");
        if (!window) { release(); return false; }

        capture = (int16_t*)heap_caps_malloc(captureB, MALLOC_CAP_8BIT);
        logHeapRequest("Audio capture buffer", captureB, capture != nullptr, "out of heap");
        if (!capture) { release(); return false; }

        ready = true;
        return true;
    }

    void release() {
        if (tensorArena) { heap_caps_free(tensorArena); tensorArena = nullptr; }
        if (window)      { heap_caps_free(window);      window = nullptr; }
        if (capture)     { heap_caps_free(capture);     capture = nullptr; }
        ready = false;
    }
};

extern AudioBuffers audioBuffers;

#endif // AUDIO_BUFFERS_H
