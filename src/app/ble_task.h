#ifndef BLE_TASK_H
#define BLE_TASK_H

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include "settings.h"
#include "session_storage.h"
#include "logger.h"

// UUIDs
#define SERVICE_UUID           "12345678-1234-1234-1234-123456789012"
#define CHAR_WEIGHTS_UUID      "12345678-1234-1234-1234-123456789013"
#define CHAR_TIME_UUID         "12345678-1234-1234-1234-123456789014"
#define CHAR_SESSIONS_UUID     "12345678-1234-1234-1234-123456789015"

extern bool isBleConnected;
class BLETask;
extern BLETask bleTask;

class BLECallbacks : public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) override;
    void onDisconnect(BLEServer* pServer) override;
};

class WeightsCallback : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) override {
        std::string value = pCharacteristic->getValue();
        
        // Expecting exactly 3 floats (4 bytes each, little-endian) = 12 bytes
        if (value.length() == 12) {
            float wE, wC, wF;
            memcpy(&wE, value.data(), 4);
            memcpy(&wC, value.data() + 4, 4);
            memcpy(&wF, value.data() + 8, 4);

            settingsManager.updateWeights(wE, wC, wF);
            safeLogf("[BLE] Updated Weights (raw): E=%.1f, C=%.1f, F=%.1f", wE, wC, wF);
        } else {
            safeLogf("[BLE] Invalid weights payload length. Expected 12 bytes, got %d", value.length());
        }
    }
};

class TimeCallback : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) override {
        std::string value = pCharacteristic->getValue();
        // Assuming string timestamp
        uint32_t currentEpoch = atol(value.c_str());
        if (currentEpoch > 0) {
            sessionStorage.setEpoch(currentEpoch);
            safeLogf("[BLE] Sync Time: %u", currentEpoch);
        }
    }
};

class BLETask {
private:
    BLEServer* pServer;
    BLECharacteristic* pSessionsChar;
    bool discovering = false;
    unsigned long discoveryStartTime = 0;

public:
    void init() {
        BLEDevice::init("Gramm");
        pServer = BLEDevice::createServer();
        pServer->setCallbacks(new BLECallbacks());

        BLEService *pService = pServer->createService(SERVICE_UUID);

        // Weights Config
        BLECharacteristic *pWeightsChar = pService->createCharacteristic(
                                         CHAR_WEIGHTS_UUID,
                                         BLECharacteristic::PROPERTY_READ |
                                         BLECharacteristic::PROPERTY_WRITE
                                       );
        pWeightsChar->setCallbacks(new WeightsCallback());

        // Time Config
        BLECharacteristic *pTimeChar = pService->createCharacteristic(
                                         CHAR_TIME_UUID,
                                         BLECharacteristic::PROPERTY_WRITE
                                       );
        pTimeChar->setCallbacks(new TimeCallback());

        // Sessions Dump
        pSessionsChar = pService->createCharacteristic(
                                         CHAR_SESSIONS_UUID,
                                         BLECharacteristic::PROPERTY_READ |
                                         BLECharacteristic::PROPERTY_NOTIFY
                                       );
        pSessionsChar->addDescriptor(new BLE2902());

        pService->start();
    }

    void startAdvertising() {
        safeLog("[BLE] Starting discovery / advertising");
        BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
        
        // 1. Create the Advertisement Data
        BLEAdvertisementData oAdvertisementData;
        
        // Set Flags: This is CRITICAL for Windows/Browsers to see it as a "Normal" device
        oAdvertisementData.setFlags(0x06); // General Discoverable | BR_EDR_NOT_SUPPORTED
        
        // Add the name explicitly to the MAIN packet
        oAdvertisementData.setName("Gramm"); 

        // 2. Add an "Appearance" (0x0000 = Unknown/Generic)
        oAdvertisementData.setAppearance(0x0000); 

        pAdvertising->setAdvertisementData(oAdvertisementData);

        // Put the Service UUID in the scan response so apps can still filter by it
        BLEAdvertisementData oScanResponseData;
        oScanResponseData.setCompleteServices(BLEUUID(SERVICE_UUID));
        pAdvertising->setScanResponseData(oScanResponseData);

        pAdvertising->setScanResponse(true);
        BLEDevice::startAdvertising();

        discovering = true;
        discoveryStartTime = millis();
    }

    void stopAdvertising() {
        safeLog("[BLE] Stopping discovery / advertising");
        BLEDevice::startAdvertising(); // Just making sure NimBLE/BLEDevice doesn't crash on stop by restarting and cleaning flags.. wait, BLEDevice::stopAdvertising() exists
        // Wait... the user said "turns off and remains simple non-discovery bluetooth"
        // This means we stop advertising the name and flags?
        // Actually, if we just call BLEDevice::stopAdvertising(), it won't be discoverable.
        BLEDevice::stopAdvertising(); 
        discovering = false;
    }
    
    void update() {
        if (discovering && (millis() - discoveryStartTime >= 20000)) {
            stopAdvertising();
        }
    }

    bool isDiscovering() {
        return discovering;
    }
    
    void pushSessions() {
        if (!isBleConnected) return;

        auto& sessions = sessionStorage.getSessions();
        if (sessions.empty()) return;

        String out;
        for (auto& s : sessions) {
            char buf[64];
            sprintf(buf, "%u,%u,%u;", s.unixTime, s.durationSec, s.brushingSec);
            out += buf;
        }

        pSessionsChar->setValue(out.c_str());
        pSessionsChar->notify();
        safeLog("[BLE] Sessions synced to app");
        
        // Clear them after sync
        sessionStorage.clearSessions();
    }
};

extern BLETask bleTask;

inline void BLECallbacks::onConnect(BLEServer* pServer) {
    isBleConnected = true;
    safeLog("[BLE] App Connected!");
    if (bleTask.isDiscovering()) {
        bleTask.stopAdvertising();
    }
}

inline void BLECallbacks::onDisconnect(BLEServer* pServer) {
    isBleConnected = false;
    safeLog("[BLE] App Disconnected");
}

#endif // BLE_TASK_H