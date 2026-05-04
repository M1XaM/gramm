#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include "../app/logger.h"
#include "../app/settings.h"
#include "../app/session_storage.h"
#include "../app/ble_task.h"

SemaphoreHandle_t serialMutex = NULL;

bool isBleConnected = false;
SettingsManager settingsManager;
SessionStorage sessionStorage;
BLETask bleTask;

int scanTime = 5; // In seconds
BLEScan* pBLEScan;

class MyAdvertisedDeviceCallbacks: public BLEAdvertisedDeviceCallbacks {
    void onResult(BLEAdvertisedDevice advertisedDevice) {
        // We will collect the devices or let them be counted
    }
};

void setup() {
    Serial.begin(115200);
    delay(1000);

    serialMutex = xSemaphoreCreateMutex();
    
    settingsManager.init();
    sessionStorage.init();
    bleTask.init();

    // Setup scanning
    pBLEScan = BLEDevice::getScan(); 
    pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
    pBLEScan->setActiveScan(true); 
    pBLEScan->setInterval(100);
    pBLEScan->setWindow(99);  

    bleTask.startAdvertising();
}

void loop() {
    if (isBleConnected) {
        safeLog("[TEST] BLE Device is currently CONNECTED");
        delay(2000);
    } else {
        safeLogf("1. Able to discover (with MAC: %s)", BLEDevice::getAddress().toString().c_str());
        BLEScanResults foundDevices = pBLEScan->start(scanTime, false);
        safeLogf("2. Found %d nearby devices: ...", foundDevices.getCount());
        for (int i = 0; i < foundDevices.getCount(); i++) {
            safeLogf("   %s", foundDevices.getDevice(i).toString().c_str());
        }
        safeLog("\n");
        pBLEScan->clearResults();
        delay(2000);
    }
}
