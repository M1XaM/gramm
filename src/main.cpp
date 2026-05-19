#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include "config.h"

// Drivers
#include "drivers/button.h"
#include "drivers/led.h"
#include "drivers/mic.h"
#include "drivers/load_cell.h"

// App Data
#include "app/state_machine.h"
#include "app/feedback_task.h"
#include "app/acoustic_task.h"
#include "app/sync_task.h"
#include "app/session_log.h"
#include "app/logger.h"
#include "app/settings.h"
#include "app/session_storage.h"
#include "app/ble_task.h"
#include "app/button_task.h"

IButton* userButton;
ILed* statusLed;
IMic* recorder;
ILoadCell* scale;

volatile BrushState currentState = HOME;
SemaphoreHandle_t serialMutex = NULL;
SessionLog currentSession = {0, 0, 0, 0, false};

// Globals defined in headers
SettingsManager settingsManager;
SessionStorage sessionStorage;
BLETask bleTask;
volatile bool isBleConnected = false;

StateMachine* stateMachine;
FeedbackTask* feedbackTask;
AcousticTask* acousticTask;
SyncTask* syncTask;
ButtonTask* buttonTask;

// --- Task wrappers ---
void syncTaskFn(void* param) {
    safeLog("[TASK] SyncBtn started");
    static unsigned long lastMemLog = 0;
    while (true) {
        syncTask->update();
        buttonTask->update();
        bleTask.update();
        if (millis() - lastMemLog >= 10000) {
            lastMemLog = millis();
            logMemStats();
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void feedbackTaskFn(void* param) {
    safeLog("[TASK] Feedback started");
    while (true) {
        feedbackTask->update();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void stateTaskFn(void* param) {
    safeLog("[TASK] State started");
    while (true) {
        stateMachine->update();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void acousticTaskFn(void* param) {
    safeLog("[TASK] Acoustic started");
    while (true) {
        acousticTask->update();
        // readChunk blocks ~500ms when LIFTED; only add delay when idle to avoid busy-loop
        if (currentState != LIFTED) {
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    serialMutex = xSemaphoreCreateMutex();
    safeLog(" --- Gramm System --- ");

    // ── Boot-time heap map ───────────────────────────────────────────────────
    // Each step logs how many bytes it consumed and the remaining free heap.
    safeLogf("[HEAP] Boot        total %u B   free %u B   max block %u B",
             ESP.getHeapSize(), ESP.getFreeHeap(), ESP.getMaxAllocHeap());

    uint32_t _h = 0;
    // Capture free heap before the next allocation block
    auto snap = [&_h]() { _h = ESP.getFreeHeap(); };
    // Print delta and new free heap; negative delta = bytes consumed
    auto logAlloc = [&_h](const char* label, bool ok = true) {
        int32_t delta = (int32_t)ESP.getFreeHeap() - (int32_t)_h;
        safeLogf("[HEAP] %-22s %+7d B   free %u B%s",
                 label, delta, (uint32_t)ESP.getFreeHeap(), ok ? "" : "  FAIL");
    };

    snap(); settingsManager.init();                                     logAlloc("Settings + NVS:");
    snap(); sessionStorage.init();                                      logAlloc("Session storage:");
    snap(); bleTask.init();                                             logAlloc("BLE stack:");
    snap(); userButton = new Button(BUTTON_PIN); userButton->init();   logAlloc("Button driver:");
    snap(); statusLed  = new Led(LED_PIN);       statusLed->init();    logAlloc("LED driver:");
    snap(); recorder   = new Mic();              recorder->init();     logAlloc("Mic + I2S DMA:");
    snap(); scale = new LoadCell(HX711_DT_PIN, HX711_SCK_PIN);
            scale->init();                                             logAlloc("LoadCell + HX711:");

    snap();
    stateMachine = new StateMachine(scale);
    feedbackTask = new FeedbackTask(statusLed);
    acousticTask = new AcousticTask(recorder);
    syncTask     = new SyncTask();
    buttonTask   = new ButtonTask(userButton);
    logAlloc("App task objects:");

    safeLog("[HEAP] ── RTOS tasks ──────────────────────────────────────");

    // SyncBtn first — owns button polling and BLE updates (most critical for UX).
    // Acoustic last — priority 3 would immediately preempt setup() if created earlier.
    auto makeTask = [](const char* name, TaskFunction_t fn, uint32_t stackB, UBaseType_t pri) {
        uint32_t before = ESP.getFreeHeap();
        bool ok = (xTaskCreate(fn, name, stackB, NULL, pri, NULL) == pdPASS);
        int32_t delta = (int32_t)ESP.getFreeHeap() - (int32_t)before;
        safeLogf("[HEAP] Task %-10s req %5u B   %+7d B   free %u B   %s",
                 name, stackB, delta, (uint32_t)ESP.getFreeHeap(), ok ? "OK" : "FAIL");
        if (!ok) {
            safeLogf("[FATAL] xTaskCreate failed for %s — halting", name);
            while (true) vTaskDelay(pdMS_TO_TICKS(1000));
        }
    };

    makeTask("SyncBtn",  syncTaskFn,     4096, 2);
    makeTask("Feedback", feedbackTaskFn, 2048, 1);
    makeTask("State",    stateTaskFn,    4096, 2);
    makeTask("Acoustic", acousticTaskFn, 8192, 3);

    safeLogf("[HEAP] Final       free %u B   max block %u B",
             ESP.getFreeHeap(), ESP.getMaxAllocHeap());
}

void loop() {
    vTaskDelay(portMAX_DELAY);
}
