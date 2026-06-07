#ifndef AUDIO_BUFFERS_H
#define AUDIO_BUFFERS_H

#include <Arduino.h>
#include <esp_heap_caps.h>
#include "logger.h"

// ── Audio framing parameters ─────────────────────────────────────────────────
// The acoustic model runs on a 500 ms frame, NON-overlapping: each step reads a
// fresh, independent 8000-sample chunk and classifies it. Two consecutive
// positive chunks count as one second of brushing (see AcousticTask).
static const size_t AUDIO_SAMPLE_RATE   = 16000;
static const size_t AUDIO_CHUNK_SAMPLES = 8000;     // 500 ms @ 16 kHz
static const size_t TENSOR_ARENA_BYTES  = 80 * 1024;

// All large, long-lived audio allocations live here. They are reserved LAZILY on
// lift (AcousticTask::loadModel) and freed on return to HOME (unloadModel) —
// keeping HOME heap free for the BLE stack. Crucially, the reservation happens
// AFTER the BLE stack has been torn down (bleTask.tearDown), so its freed blocks
// have coalesced into one large contiguous region and both allocations (~80 KB
// arena + 16 KB chunk) fit without fragmentation. BLE is brought back up once
// the buffers are freed.
//
// One audio buffer:
//   - audioBuffer: the full 500 ms frame read from I2S DMA and handed to the model
struct AudioBuffers {
    uint8_t* tensorArena = nullptr;
    int16_t* audioBuffer = nullptr;   // AUDIO_CHUNK_SAMPLES
    bool ready = false;

    // Reserve the arena + audio buffer. Each is logged via logHeapRequest in the
    // "[HEAP] <Component> require <N>B [granted|refused: ...]" form. If either
    // fails we roll back so we never sit on a half-built pool.
    bool reserve() {
        const size_t arenaB = TENSOR_ARENA_BYTES;
        const size_t bufB   = AUDIO_CHUNK_SAMPLES * sizeof(int16_t);

        tensorArena = (uint8_t*)heap_caps_malloc(arenaB, MALLOC_CAP_8BIT);
        logHeapRequest("Model tensor arena", arenaB, tensorArena != nullptr,
                       "no contiguous block this large");
        if (!tensorArena) { release(); return false; }

        audioBuffer = (int16_t*)heap_caps_malloc(bufB, MALLOC_CAP_8BIT);
        logHeapRequest("Audio chunk buffer", bufB, audioBuffer != nullptr, "out of heap");
        if (!audioBuffer) { release(); return false; }

        ready = true;
        return true;
    }

    void release() {
        if (tensorArena) { heap_caps_free(tensorArena); tensorArena = nullptr; }
        if (audioBuffer) { heap_caps_free(audioBuffer); audioBuffer = nullptr; }
        ready = false;
    }
};

extern AudioBuffers audioBuffers;

#endif // AUDIO_BUFFERS_H
