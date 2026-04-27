#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include "config.h"

// Pulling in Mocks for initial development
#include "test/mocks/mock_button.h"
#include "test/mocks/mock_led.h"
#include "test/mocks/mock_mic.h"
#include "test/mocks/mock_load_cell.h"
#include "app/state_machine.h"
#include "app/feedback_task.h"
#include "app/acoustic_task.h"
#include "app/sync_task.h"
#include "app/session_log.h"
#include "app/logger.h"

IButton* userButton;
ILed* statusLed;
IMic* recorder;
ILoadCell* scale;

volatile BrushState currentState = HOME;
SemaphoreHandle_t serialMutex = NULL;
SessionLog currentSession = {0, 0, 0, 0, false};

StateMachine* stateMachine;
FeedbackTask* feedbackTask;
AcousticTask* acousticTask;
SyncTask* syncTask;

// --- Task wrappers ---

void stateTaskFn(void* param) {
    while (true) {
        stateMachine->update();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void acousticTaskFn(void* param) {
    while (true) {
        acousticTask->update();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void feedbackTaskFn(void* param) {
    while (true) {
        feedbackTask->update();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void syncTaskFn(void* param) {
    while (true) {
        syncTask->update();
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    serialMutex = xSemaphoreCreateMutex();

    safeLog(" --- Gramm System [MOCK MODE] --- ");

    // Initialize Mocks
    userButton = new MockButton();
    userButton->init();

    statusLed = new MockLed(LED_PIN);
    statusLed->init();

    recorder = new MockMic();
    recorder->init();

    scale = new MockLoadCell();
    scale->init();

    // Initialize app-layer objects
    stateMachine = new StateMachine(scale);
    feedbackTask = new FeedbackTask(statusLed);
    acousticTask = new AcousticTask(recorder);
    syncTask = new SyncTask();

    safeLog("Mock system setup complete. Starting RTOS tasks.");

    // Spawn FreeRTOS tasks. Priority: higher number = higher priority.
    // Acoustic (3) > State (2) > Feedback (1) = Sync (1)
    xTaskCreate(acousticTaskFn, "Acoustic", 4096, NULL, 3, NULL);
    xTaskCreate(stateTaskFn,    "State",    4096, NULL, 2, NULL);
    xTaskCreate(feedbackTaskFn, "Feedback", 4096, NULL, 1, NULL);
    xTaskCreate(syncTaskFn,     "Sync",     4096, NULL, 1, NULL);
}

void loop() {
    // All work happens in FreeRTOS tasks. loop() yields forever.
    vTaskDelay(portMAX_DELAY);
}
