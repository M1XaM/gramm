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

#endif // LOGGER_H
