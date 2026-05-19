#ifndef BLE_TASK_H
#define BLE_TASK_H

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <esp_gap_ble_api.h>
#include <BLE2902.h>
#include "settings.h"
#include "session_storage.h"
#include "logger.h"

// UUIDs
#define SERVICE_UUID           "12345678-1234-1234-1234-123456789012"
#define CHAR_WEIGHTS_UUID      "12345678-1234-1234-1234-123456789013"
#define CHAR_TIME_UUID         "12345678-1234-1234-1234-123456789014"
#define CHAR_SESSIONS_UUID     "12345678-1234-1234-1234-123456789015"
#define CHAR_LOADCELL_UUID     "12345678-1234-1234-1234-123456789016"
#define CHAR_BUTTON_UUID       "12345678-1234-1234-1234-123456789017"
#define CHAR_MIC_UUID          "12345678-1234-1234-1234-123456789018"

extern volatile bool isBleConnected;
class BLETask;
extern BLETask bleTask;

class BLECallbacks : public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) override;
    void onConnect(BLEServer* pServer, esp_ble_gatts_cb_param_t* param) override;
    void onDisconnect(BLEServer* pServer) override;
};

class WeightsCallback : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) override;
};

class TimeCallback : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) override {
        std::string value = pCharacteristic->getValue();
        uint32_t currentEpoch = atol(value.c_str());
        if (currentEpoch > 0) {
            sessionStorage.setEpoch(currentEpoch);
            safeLogf("[BLE] <- Client action: Sync Time = %u", currentEpoch);
        } else {
            safeLogf("[BLE] <- Client action: Sync Time INVALID (payload='%s')", value.c_str());
        }
    }
};

class BLETask {
private:
    BLEServer* pServer;
    BLECharacteristic* pSessionsChar;
    BLECharacteristic* pLoadcellChar = nullptr;
    BLECharacteristic* pButtonChar = nullptr;
    BLECharacteristic* pMicChar = nullptr;
    SemaphoreHandle_t bleMutex = nullptr;
    volatile int8_t pendingSaveSlot = -1; // 0=empty, 1=cup, 2=cup-with-toothbrush, -1=none
    bool discovering = false;
    bool reconnecting = false;
    unsigned long discoveryStartTime = 0;
    static const unsigned long DISCOVERY_WINDOW_MS = 20000;
    static const uint16_t DIRECTED_ADV_INTERVAL = 0x0C80; // 2s in 0.625ms units
    esp_bd_addr_t lastPeerAddress = {0};
    esp_ble_addr_type_t lastPeerAddrType = BLE_ADDR_TYPE_PUBLIC;
    bool hasLastPeer = false;

    static void copyBdAddr(esp_bd_addr_t dest, const esp_bd_addr_t src) {
        memcpy(dest, src, sizeof(esp_bd_addr_t));
    }

    static String formatBdAddr(const esp_bd_addr_t addr) {
        char buf[18];
        sprintf(buf, "%02X:%02X:%02X:%02X:%02X:%02X",
                addr[0], addr[1], addr[2], addr[3], addr[4], addr[5]);
        return String(buf);
    }

public:
    void init() {
        bleMutex = xSemaphoreCreateMutex();

        BLEDevice::init("Gramm");
        pServer = BLEDevice::createServer();
        pServer->setCallbacks(new BLECallbacks());

        // Reserve enough attribute handles for the full characteristic set.
        // Default is 15, which silently drops chars past that point (the
        // ESP32 BLE stack creates the BLEService with a fixed handle pool).
        //
        //   Service decl:                       1
        //   Weights (READ+WRITE):               2
        //   Time (WRITE):                       2
        //   Sessions (READ+NOTIFY+CCCD):        3
        //   Loadcell (READ+NOTIFY+CCCD):        3
        //   Button (READ+NOTIFY+CCCD):          3
        //   Mic (READ+NOTIFY+CCCD):             3
        //   SaveSlot (WRITE):                   2
        //                                      ---
        //                                       19
        BLEService *pService = pServer->createService(BLEUUID(SERVICE_UUID), 30, 0);

        // Weights Config
        BLECharacteristic *pWeightsChar = pService->createCharacteristic(
                                         CHAR_WEIGHTS_UUID,
                                         BLECharacteristic::PROPERTY_READ |
                                         BLECharacteristic::PROPERTY_WRITE
                                       );
        pWeightsChar->setCallbacks(new WeightsCallback());

        // Seed initial value so the client's read-modify-write reset cycle has
        // 12 valid bytes to read. Without this, the first GATT read returns 0
        // bytes, the mobile reset path throws on getUint8(0), and the write
        // never reaches the device.
        {
            AppSettings s = settingsManager.getSettings();
            float seed[3] = { s.weightEmpty, s.weightCup, s.weightFull };
            pWeightsChar->setValue((uint8_t*)seed, sizeof(seed));
        }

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

        // Live Loadcell (float32 LE grams)
        pLoadcellChar = pService->createCharacteristic(
                                         CHAR_LOADCELL_UUID,
                                         BLECharacteristic::PROPERTY_READ |
                                         BLECharacteristic::PROPERTY_NOTIFY
                                       );
        pLoadcellChar->addDescriptor(new BLE2902());

        // Live Button (uint8 0/1)
        pButtonChar = pService->createCharacteristic(
                                         CHAR_BUTTON_UUID,
                                         BLECharacteristic::PROPERTY_READ |
                                         BLECharacteristic::PROPERTY_NOTIFY
                                       );
        pButtonChar->addDescriptor(new BLE2902());

        // Live Mic / brushing probability (uint8 0..100)
        pMicChar = pService->createCharacteristic(
                                         CHAR_MIC_UUID,
                                         BLECharacteristic::PROPERTY_READ |
                                         BLECharacteristic::PROPERTY_NOTIFY
                                       );
        pMicChar->addDescriptor(new BLE2902());

        pService->start();
    }

    void notifyLoadcell(float grams) {
        if (!isBleConnected || !pLoadcellChar) return;
        if (xSemaphoreTake(bleMutex, pdMS_TO_TICKS(10)) != pdTRUE) return;
        pLoadcellChar->setValue((uint8_t*)&grams, sizeof(float));
        pLoadcellChar->notify();
        xSemaphoreGive(bleMutex);
    }

    void notifyButton(bool pressed) {
        if (!isBleConnected || !pButtonChar) return;
        if (xSemaphoreTake(bleMutex, pdMS_TO_TICKS(10)) != pdTRUE) return;
        uint8_t b = pressed ? 1 : 0;
        pButtonChar->setValue(&b, 1);
        pButtonChar->notify();
        xSemaphoreGive(bleMutex);
    }

    void notifyMic(uint8_t value0to100) {
        if (!isBleConnected || !pMicChar) return;
        if (xSemaphoreTake(bleMutex, pdMS_TO_TICKS(10)) != pdTRUE) return;
        pMicChar->setValue(&value0to100, 1);
        pMicChar->notify();
        xSemaphoreGive(bleMutex);
    }

    // Called from the BLE thread when the client writes the SaveSlot char.
    void requestSaveSlot(int8_t slot) {
        if (slot >= 0 && slot <= 2) pendingSaveSlot = slot;
    }

    // Called from the main loop / state machine tick. Returns -1 if no save
    // is pending, else 0/1/2 and clears the flag.
    int8_t takePendingSaveSlot() {
        int8_t s = pendingSaveSlot;
        if (s >= 0) pendingSaveSlot = -1;
        return s;
    }

    void startAdvertising() {
        safeLog("[BLE] Starting discovery / advertising (20s window)");
        stopDirectedAdvertising();
        reconnecting = false;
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
        BLEDevice::stopAdvertising();
        discovering = false;
    }

    void startDirectedAdvertising() {
        if (!hasLastPeer) {
            safeLog("[BLE] Skip directed advertising (no known peer)");
            return;
        }
        if (isBleConnected) return;

        BLEDevice::stopAdvertising();

        esp_ble_adv_params_t params = {};
        params.adv_int_min = DIRECTED_ADV_INTERVAL;
        params.adv_int_max = DIRECTED_ADV_INTERVAL;
        params.adv_type = ADV_TYPE_DIRECT_IND_LOW;
        params.own_addr_type = BLE_ADDR_TYPE_PUBLIC;
        params.channel_map = ADV_CHNL_ALL;
        params.adv_filter_policy = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY;
        params.peer_addr_type = lastPeerAddrType;
        copyBdAddr(params.peer_addr, lastPeerAddress);

        esp_err_t err = esp_ble_gap_start_advertising(&params);
        if (err != ESP_OK) {
            safeLogf("[BLE] Directed advertising failed (%d)", err);
            reconnecting = false;
            return;
        }
        reconnecting = true;
        safeLogf("[BLE] Directed advertising to %s", formatBdAddr(lastPeerAddress).c_str());
    }

    void stopDirectedAdvertising() {
        if (!reconnecting) return;
        esp_ble_gap_stop_advertising();
        reconnecting = false;
    }
    
    void update() {
        if (discovering && millis() - discoveryStartTime >= DISCOVERY_WINDOW_MS) {
            safeLog("[BLE] Discovery timeout (20s) reached");
            stopAdvertising();
        }
    }

    bool isDiscovering() {
        return discovering;
    }

    bool isReconnecting() {
        return reconnecting;
    }

    void rememberPeer(const esp_bd_addr_t addr, esp_ble_addr_type_t addrType) {
        copyBdAddr(lastPeerAddress, addr);
        lastPeerAddrType = addrType;
        hasLastPeer = true;
        safeLogf("[BLE] Remembered peer %s", formatBdAddr(lastPeerAddress).c_str());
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

inline void WeightsCallback::onWrite(BLECharacteristic *pCharacteristic) {
    std::string value = pCharacteristic->getValue();

    // Length discriminator:
    //   12 bytes -> full weights write (three floats LE, existing behavior)
    //   1 byte   -> Save Slot command (0=empty, 1=cup, 2=cup-with-toothbrush)
    // We piggyback both on the Weights characteristic to avoid adding a
    // second write char (the ESP32 BLE stack has a tight attribute-handle
    // budget per service, and adding chars past that point fails silently).
    if (value.length() == 1) {
        int8_t slot = (int8_t)value[0];
        const char* name = (slot == 0) ? "empty"
                         : (slot == 1) ? "cup"
                         : (slot == 2) ? "cup with toothbrush"
                         : "INVALID";
        if (slot < 0 || slot > 2) {
            safeLogf("[BLE] <- Client action: Save Slot INVALID (slot=%d)", slot);
            return;
        }
        safeLogf("[BLE] <- Client action: Save Slot request '%s' (will capture next tick)", name);
        bleTask.requestSaveSlot(slot);
        return;
    }

    if (value.length() == 12) {
        float wE, wC, wF;
        memcpy(&wE, value.data(), 4);
        memcpy(&wC, value.data() + 4, 4);
        memcpy(&wF, value.data() + 8, 4);

        AppSettings prev = settingsManager.getSettings();
        settingsManager.updateWeights(wE, wC, wF);

        safeLog("[BLE] <- Client action: Write Weights");
        safeLogf("[BLE]    payload: E=%.2f, C=%.2f, F=%.2f", wE, wC, wF);

        struct { const char* name; float prevVal; float newVal; } slots[] = {
            { "empty",              prev.weightEmpty, wE },
            { "cup",                prev.weightCup,   wC },
            { "cup with toothbrush", prev.weightFull, wF },
        };
        for (auto& s : slots) {
            if (fabs(s.prevVal - s.newVal) < 0.001f) continue;
            if (s.newVal == 0.0f) {
                safeLogf("[BLE]    -> RESET %s (was %.2f g)", s.name, s.prevVal);
            } else {
                safeLogf("[BLE]    -> SET %s: %.2f g -> %.2f g", s.name, s.prevVal, s.newVal);
            }
        }
        return;
    }

    safeLogf("[BLE] <- Client action: Weights write INVALID length (got %d, expected 1 or 12)",
             value.length());
}

// Helper for the main loop / state machine: if the client has requested a
// "Save <slot>" action, capture `currentWeight` into the appropriate slot
// in settingsManager. No-op if nothing pending.
inline void processPendingSaveSlot(float currentWeight) {
    int8_t saveSlot = bleTask.takePendingSaveSlot();
    if (saveSlot < 0) return;
    AppSettings s = settingsManager.getSettings();
    float wE = (saveSlot == 0) ? currentWeight : s.weightEmpty;
    float wC = (saveSlot == 1) ? currentWeight : s.weightCup;
    float wF = (saveSlot == 2) ? currentWeight : s.weightFull;
    settingsManager.updateWeights(wE, wC, wF);
    const char* name = (saveSlot == 0) ? "empty"
                     : (saveSlot == 1) ? "cup"
                     : "cup with toothbrush";
    safeLogf("[BLE]    -> SAVED %s slot = %.2f g", name, currentWeight);
}

inline void BLECallbacks::onConnect(BLEServer* pServer) {
    isBleConnected = true;
    safeLog("[BLE] <- Client action: Connect (GATT link established)");
    bleTask.stopAdvertising();
    bleTask.stopDirectedAdvertising();
}

inline void BLECallbacks::onConnect(BLEServer* pServer, esp_ble_gatts_cb_param_t* param) {
    (void)pServer;
    if (param) {
        bleTask.rememberPeer(param->connect.remote_bda, param->connect.ble_addr_type);
    }
}

inline void BLECallbacks::onDisconnect(BLEServer* pServer) {
    isBleConnected = false;
    safeLog("[BLE] <- Client action: Disconnect");
    bleTask.stopAdvertising();
    bleTask.startDirectedAdvertising();
}

#endif // BLE_TASK_H