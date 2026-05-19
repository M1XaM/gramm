// BLE advertising test.
//
// Boots the Gramm BLE service and waits for a 3-second button hold to start
// the 20-second discovery window (matching the main-app flow). LED gives
// visual feedback: two fast blips per cycle while discovering, off otherwise.
// After disconnect, directed advertising to the last peer resumes automatically.

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "../config.h"
#include "../drivers/button.h"
#include "../drivers/led.h"
#include "../app/logger.h"
#include "../app/settings.h"
#include "../app/session_storage.h"
#include "../app/ble_task.h"

SemaphoreHandle_t serialMutex = NULL;
volatile bool isBleConnected = false;
SettingsManager settingsManager;
SessionStorage sessionStorage;
BLETask bleTask;

Button* btn;
Led* led;

void ledTaskFn(void*) {
    int state = 0;
    while (true) {
        if (bleTask.isDiscovering()) {
            state = (state + 1) % 9;
            (state == 0 || state == 2) ? led->turnOn() : led->turnOff();
            vTaskDelay(pdMS_TO_TICKS(150));
        } else {
            led->turnOff();
            state = 0;
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    serialMutex = xSemaphoreCreateMutex();
    safeLog(" --- Gramm test_ble --- ");

    settingsManager.init();
    sessionStorage.init();
    bleTask.init();
    // Advertising starts only after 3-second button hold (see loop)

    btn = new Button(BUTTON_PIN);
    btn->init();

    led = new Led(LED_PIN);
    led->init();

    xTaskCreate(ledTaskFn, "LED", 1024, NULL, 1, NULL);

    safeLog("[TEST] Hold button 3s to start BLE discovery.");
}

static unsigned long btnPressStart = 0;
static bool btnWasPressed = false;
static bool bleTriggered = false;

void loop() {
    bleTask.update(); // handle 20s discovery timeout

    bool pressed = btn->isPressed();

    if (pressed && !btnWasPressed) {
        btnWasPressed = true;
        btnPressStart = millis();
        bleTriggered = false;
    } else if (!pressed && btnWasPressed) {
        btnWasPressed = false;
    } else if (pressed && btnWasPressed && !bleTriggered) {
        if (!bleTask.isDiscovering() && !isBleConnected &&
            millis() - btnPressStart >= 3000) {
            safeLog("[TEST] 3s hold -> starting BLE discovery");
            bleTask.startAdvertising();
            bleTriggered = true;
        }
    }

    safeLogf("[BLE] connected=%d | discovering=%d | reconnecting=%d",
             isBleConnected ? 1 : 0,
             bleTask.isDiscovering() ? 1 : 0,
             bleTask.isReconnecting() ? 1 : 0);

    delay(1000);
}
