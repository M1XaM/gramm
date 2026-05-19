// Combined load-cell + BLE integration test.
//
// Boots the Gramm BLE service (see docs/BLE_PROTOCOL.md) alongside the HX711
// load cell so you can exercise the mobile client's "Reset empty / Reset cup /
// Reset toothbrush" buttons end-to-end. Each of those buttons reads the current
// 12-byte Weights characteristic, zeroes one slot (offsets 0/4/8), and writes
// it back; this test logs the resulting stored slots to serial so you can
// confirm the write landed.
//
// Wiring assumed from src/config.h: HX711 on HX711_DT_PIN/HX711_SCK_PIN, the
// physical button on BUTTON_PIN. The physical button still re-tares the live
// scale reading; the mobile buttons only update the stored slot weights.

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "../config.h"
#include "../drivers/load_cell.h"
#include "../drivers/button.h"
#include "../drivers/led.h"
#include "../app/logger.h"
#include "../app/settings.h"
#include "../app/session_storage.h"
#include "../app/ble_task.h"

// Globals required by the headers above (mirroring main.cpp).
SemaphoreHandle_t serialMutex = NULL;
volatile bool isBleConnected = false;
SettingsManager settingsManager;
SessionStorage sessionStorage;
BLETask bleTask;

LoadCell* loadCell;
Button* btn;
Led* led;

void setup() {
    Serial.begin(115200);
    delay(1000);

    serialMutex = xSemaphoreCreateMutex();
    safeLog(" --- Gramm test_load_ble --- ");

    settingsManager.init();
    sessionStorage.init();
    bleTask.init();
    // BLE advertising only starts after a 3-second button hold (see loop())

    loadCell = new LoadCell(HX711_DT_PIN, HX711_SCK_PIN, 1.0f);
    loadCell->init();

    btn = new Button(BUTTON_PIN);
    btn->init();

    led = new Led(LED_PIN);
    led->init();

    safeLog("[TEST] Calibrating (1s, don't touch)...");
    delay(1000);
    loadCell->tare();
    safeLog("[TEST] Tared. Hold button 3s to start BLE discovery, short press to re-tare.");
}

static unsigned long btnPressStart = 0;
static bool btnWasPressed = false;
static bool bleTriggered = false;

void loop() {
    bleTask.update(); // handle 20s discovery timeout

    // LED BLE discovery blink: two fast blips per ~1.2s cycle
    {
        static unsigned long lastBleBlink = 0;
        static int bleBlinkState = 0;
        unsigned long now = millis();
        if (bleTask.isDiscovering()) {
            if (now - lastBleBlink >= 150) {
                lastBleBlink = now;
                bleBlinkState = (bleBlinkState + 1) % 9;
                (bleBlinkState == 0 || bleBlinkState == 2) ? led->turnOn() : led->turnOff();
            }
        } else {
            led->turnOff();
            bleBlinkState = 0;
        }
    }

    bool pressed = btn->isPressed();

    if (pressed && !btnWasPressed) {
        // Falling edge: button just pressed
        btnWasPressed = true;
        btnPressStart = millis();
        bleTriggered = false;
    } else if (!pressed && btnWasPressed) {
        // Rising edge: button released
        btnWasPressed = false;
        if (!bleTriggered) {
            // Short press — re-tare
            safeLog("[TEST] Button short press -> re-tare");
            loadCell->tare();
        }
    } else if (pressed && btnWasPressed && !bleTriggered) {
        // Still held — check for 3s BLE trigger
        if (!bleTask.isDiscovering() && !isBleConnected &&
            millis() - btnPressStart >= 3000) {
            safeLog("[TEST] 3s hold -> starting BLE discovery");
            bleTask.startAdvertising();
            bleTriggered = true;
        }
    }

    float weight = loadCell->getWeight();

    // If the mobile client has fired a "Save <slot>" event, capture the
    // current reading into the appropriate slot in settingsManager.
    processPendingSaveSlot(weight);

    // Show what the BLE Weights characteristic has stored — this is what the
    // client's reset buttons mutate. Empty/cup/full should reflect the latest
    // write from the app.
    AppSettings s = settingsManager.getSettings();
    safeLogf("Weight=%.2f g | slots: E=%.2f C=%.2f F=%.2f | calibrated=%d | BLE=%d",
             weight, s.weightEmpty, s.weightCup, s.weightFull,
             s.isCalibrated ? 1 : 0, isBleConnected ? 1 : 0);

    delay(200);
}
