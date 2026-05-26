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
    safeLogf("[MEM] Heap total: %u B | free: %u B | max block: %u B",
             ESP.getHeapSize(), ESP.getFreeHeap(), ESP.getMaxAllocHeap());
}

// Per-component allocation log: [MEM] <name> <N> B requested <allocated|disapproved>
inline void logMemAlloc(const char* component, size_t bytes, bool ok) {
    safeLogf("[MEM] %s %u B requested %s",
             component, (unsigned)bytes, ok ? "allocated" : "disapproved");
}

#endif // LOGGER_H
