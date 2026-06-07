#ifndef LOGGER_H
#define LOGGER_H

#include <Arduino.h>
#include <stdarg.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

extern SemaphoreHandle_t serialMutex;

inline void safeLog(const char* msg) {
    if (serialMutex) xSemaphoreTake(serialMutex, portMAX_DELAY);
    Serial.println(msg);
    if (serialMutex) xSemaphoreGive(serialMutex);
}

inline void safeLogf(const char* fmt, ...) {
    char buf[128];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    safeLog(buf);
}

inline void logMemStats() {
    safeLogf("[HEAP] total: %u B | free: %u B | max block: %u B",
             ESP.getHeapSize(), ESP.getFreeHeap(), ESP.getMaxAllocHeap());
}

// Per-component request log, in the form the FLOW asks for:
//   [HEAP] <Component> require <N>B [granted]
//   [HEAP] <Component> require <N>B [refused: <cause>]
// `cause` is ignored when granted; pass the reason the allocation could not
// be satisfied (e.g. "out of heap", "no contiguous block") when refused.
inline void logHeapRequest(const char* component, size_t bytes, bool granted,
                           const char* cause = "") {
    if (granted) {
        safeLogf("[HEAP] %s require %uB [granted]", component, (unsigned)bytes);
    } else {
        safeLogf("[HEAP] %s require %uB [refused: %s]",
                 component, (unsigned)bytes, cause);
    }
}

// Back-compat shim for call sites that still report a raw alloc result.
inline void logMemAlloc(const char* component, size_t bytes, bool ok) {
    logHeapRequest(component, bytes, ok, "out of heap");
}

#endif // LOGGER_H
