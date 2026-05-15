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
#include "../app/logger.h"
#include "../app/settings.h"
#include "../app/session_storage.h"
#include "../app/ble_task.h"

// Globals required by the headers above (mirroring main.cpp).
SemaphoreHandle_t serialMutex = NULL;
bool isBleConnected = false;
SettingsManager settingsManager;
SessionStorage sessionStorage;
BLETask bleTask;

LoadCell* loadCell;
Button* btn;

void setup() {
    Serial.begin(115200);
    delay(1000);

    serialMutex = xSemaphoreCreateMutex();
    safeLog(" --- Gramm test_load_ble --- ");

    settingsManager.init();
    sessionStorage.init();
    bleTask.init();

    loadCell = new LoadCell(HX711_DT_PIN, HX711_SCK_PIN, 1.0f);
    loadCell->init();

    btn = new Button(BUTTON_PIN);
    btn->init();

    safeLog("[TEST] Calibrating (1s, don't touch)...");
    delay(1000);
    loadCell->tare();
    safeLog("[TEST] Tared. Connect from the mobile app and press 'Reset empty/cup/toothbrush'.");
}

void loop() {
    // Physical button still re-tares the live reading so the test rig stays usable.
    if (btn->isPressed()) {
        safeLog("[TEST] Button pressed -> re-tare");
        loadCell->tare();
        delay(500);
        return;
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
