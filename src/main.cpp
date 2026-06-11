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
#include "app/audio_buffers.h"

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
AudioBuffers audioBuffers;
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
    // Each component reports how much heap it required and whether the request
    // could be satisfied, in the form:
    //   [HEAP] <Component> require <N>B [granted]
    //   [HEAP] <Component> require <N>B [refused: <cause>]
    safeLogf("[HEAP] Boot total %u B | free %u B | max block %u B",
             ESP.getHeapSize(), ESP.getFreeHeap(), ESP.getMaxAllocHeap());

    uint32_t _h = 0;
    // Capture free heap before a component initialises.
    auto snap = [&_h]() { _h = ESP.getFreeHeap(); };
    // Report consumed bytes (what the component required) and grant/refusal.
    // `ok=false` means the component's own allocation failed (e.g. a `new`
    // returned nullptr); `cause` describes why.
    auto reqLog = [&_h](const char* name, bool ok = true, const char* cause = "out of heap") {
        int32_t consumed = (int32_t)_h - (int32_t)ESP.getFreeHeap();
        logHeapRequest(name, consumed < 0 ? 0 : (size_t)consumed, ok, cause);
    };

    snap(); settingsManager.init();   reqLog("Settings + NVS");
    snap(); sessionStorage.init();    reqLog("Session storage");

    // NOTE: the model arena + audio buffers are NOT reserved here. The BLE stack
    // (Bluedroid) needs a large slice of heap to accept GATT connections, and the
    // ~94 KB arena + buffers sitting resident in HOME starves it. They are instead
    // allocated lazily on lift — but only AFTER the BLE stack is torn down
    // (bleTask.tearDown), which coalesces the fragmented runtime heap into one
    // large contiguous block big enough for the arena. On return to HOME the
    // buffers are freed and BLE is brought back up (see AcousticTask::loadModel /
    // unloadModel and BLETask::tearDown / bringUp). They log their [HEAP]
    // require/granted lines at lift time.
    snap(); bleTask.init();                                            reqLog("BLE stack");
    // Confirm the BLE stack left enough headroom for connection setup.
    safeLogf("[HEAP] free after BLE init %u B | max block %u B",
             ESP.getFreeHeap(), ESP.getMaxAllocHeap());
    snap(); userButton = new Button(BUTTON_PIN); userButton->init();
            reqLog("Button driver", userButton != nullptr);
    snap(); statusLed  = new Led(LED_PIN);       statusLed->init();
            reqLog("LED driver", statusLed != nullptr);
    snap(); recorder   = new Mic();              recorder->init();
            reqLog("Mic + I2S DMA", recorder != nullptr);
    snap(); scale = new LoadCell(HX711_DT_PIN, HX711_SCK_PIN); scale->init();
            reqLog("LoadCell + HX711", scale != nullptr);

    snap();
    stateMachine = new StateMachine(scale);
    feedbackTask = new FeedbackTask(statusLed);
    acousticTask = new AcousticTask(recorder);
    syncTask     = new SyncTask();
    buttonTask   = new ButtonTask(userButton);
    reqLog("App task objects",
           stateMachine && feedbackTask && acousticTask && syncTask && buttonTask);

    safeLog("[HEAP] ── RTOS task stacks ───────────────────────────────");

    // Priorities (higher = wins the CPU):
    //   State    (4) — load-cell sampling + lift/return detection. HIGHEST so its
    //                  HX711 read can't be preempted mid-sample by the acoustic
    //                  inference; that contention was corrupting weight reads
    //                  during a session. It yields while waiting on the HX711
    //                  (wait_ready_timeout calls yield), so audio is not starved.
    //   Acoustic (3) — mic + model inference; its readChunk() blocks ~500 ms on
    //                  I2S DMA, leaving plenty of room for State to run.
    //   SyncBtn  (2) — button polling + BLE updates.
    //   Feedback (1) — LED, lowest.
    // Each task's stack is its memory requirement; a refused (failed) create
    // halts the device since the flow can't run a task short.
    auto makeTask = [](const char* name, TaskFunction_t fn, uint32_t stackB, UBaseType_t pri) {
        bool ok = (xTaskCreate(fn, name, stackB, NULL, pri, NULL) == pdPASS);
        logHeapRequest(name, stackB, ok, "xTaskCreate out of heap");
        if (!ok) {
            safeLogf("[FATAL] xTaskCreate failed for %s — halting", name);
            while (true) vTaskDelay(pdMS_TO_TICKS(1000));
        }
    };

    makeTask("Task SyncBtn",  syncTaskFn,     4096, 2);
    makeTask("Task Feedback", feedbackTaskFn, 2048, 1);
    makeTask("Task State",    stateTaskFn,    4096, 4);
    makeTask("Task Acoustic", acousticTaskFn, 8192, 3);

    safeLogf("[HEAP] Final free %u B | max block %u B",
             ESP.getFreeHeap(), ESP.getMaxAllocHeap());
}

void loop() {
    vTaskDelay(portMAX_DELAY);
}
