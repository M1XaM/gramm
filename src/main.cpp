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
bool isBleConnected = false;

StateMachine* stateMachine;
FeedbackTask* feedbackTask;
AcousticTask* acousticTask;
SyncTask* syncTask;
ButtonTask* buttonTask;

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
        buttonTask->update();
        bleTask.update();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    serialMutex = xSemaphoreCreateMutex();
    safeLog(" --- Gramm System --- ");

    settingsManager.init();
    sessionStorage.init();
    bleTask.init();

    userButton = new Button(BUTTON_PIN);
    userButton->init();

    statusLed = new Led(LED_PIN);
    statusLed->init();

    recorder = new Mic();
    recorder->init();

    scale = new LoadCell(HX711_DT_PIN, HX711_SCK_PIN);
    scale->init();

    stateMachine = new StateMachine(scale);
    feedbackTask = new FeedbackTask(statusLed);
    acousticTask = new AcousticTask(recorder);
    syncTask = new SyncTask();
    buttonTask = new ButtonTask(userButton);

    safeLog("System setup complete. Starting RTOS tasks.");

    xTaskCreate(acousticTaskFn, "Acoustic", 4096, NULL, 3, NULL);
    xTaskCreate(stateTaskFn,    "State",    4096, NULL, 2, NULL);
    xTaskCreate(feedbackTaskFn, "Feedback", 4096, NULL, 1, NULL);
    xTaskCreate(syncTaskFn,     "SyncBtn",  4096, NULL, 1, NULL);
}

void loop() {
    vTaskDelay(portMAX_DELAY);
}
