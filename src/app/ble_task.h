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

// Fires when the client enables (or disables) notifications on the Sessions
// characteristic — i.e. right after it (re)connects and subscribes. We use the
// "notifications enabled" edge to flush any sessions stored while the phone was
// away, so reconnecting actually delivers them. (pushSessions on its own only
// ran at session-completion time, which silently dropped data if the phone was
// mid-reconnect.) onWrite is defined at the bottom, once BLETask is complete.
class SessionsCccdCallback : public BLEDescriptorCallbacks {
    void onWrite(BLEDescriptor* pDescriptor) override;
};

class BLETask {
private:
    BLEServer* pServer;
    BLECharacteristic* pSessionsChar;
    BLECharacteristic* pLoadcellChar = nullptr;
    BLECharacteristic* pButtonChar = nullptr;
    BLECharacteristic* pMicChar = nullptr;
    SemaphoreHandle_t bleMutex = nullptr;
    // True only while the BLE (Bluedroid) stack is up. Set false by tearDown()
    // (called on lift to free a contiguous heap block for the model arena) and
    // true again by bringUp() on return to HOME. ALL BLE work — notify*,
    // advertising, update() — is gated on this so it no-ops while the stack is
    // gone. volatile: written on the Acoustic task, read on SyncBtn/State tasks.
    volatile bool started = false;
    volatile int8_t pendingSaveSlot = -1; // 0=empty, 1=cup, 2=cup-with-toothbrush, -1=none
    bool discovering = false;
    bool reconnecting = false;
    unsigned long discoveryStartTime = 0;
    static const unsigned long DISCOVERY_WINDOW_MS = 20000;
    // Advertising intervals (0.625 ms units). These MUST stay fast enough for a
    // central to *establish a connection*, not just discover the device: Chrome/
    // BlueZ misses connection windows on slow advertising and fails with
    // "Connection attempt failed", even though the device still shows up in the
    // scan. A previous 2s reconnect interval broke browser connects for exactly
    // this reason; reconnect now stays brisk (~150 ms). nRF Connect tolerates slow
    // advertising, which is why the phone kept working.
    static const uint16_t DISCOVERY_ADV_MIN  = 0x0020;     // 20 ms  (active discovery)
    static const uint16_t DISCOVERY_ADV_MAX  = 0x0040;     // 40 ms
    static const uint16_t RECONNECT_ADV_MIN  = 0x00A0;     // 100 ms (idle reconnect)
    static const uint16_t RECONNECT_ADV_MAX  = 0x00F0;     // ~150 ms
    esp_bd_addr_t lastPeerAddress = {0};
    esp_ble_addr_type_t lastPeerAddrType = BLE_ADDR_TYPE_PUBLIC;
    bool hasLastPeer = false;

    // Connection events are deferred out of the BLE host-task callback context
    // (which must not block on Serial/advertising calls — that stalls the stack
    // during a central's connect window, e.g. Chrome's strict timing) and drained
    // in update() from the SyncBtn task. Mirrors the existing pendingSaveSlot
    // deferral pattern.
    volatile bool connectPending = false;
    volatile bool disconnectPending = false;
    volatile bool peerPending = false;
    // True while the client has notifications enabled on the Sessions char (set
    // by its CCCD callback). While true, update() keeps trying to flush stored
    // sessions until storage is empty — so reconnecting always delivers pending
    // data, and we never notify (and clear) before the client is listening.
    volatile bool sessionsNotifyEnabled = false;
    bool prevNotifyEnabled = false;   // (SyncBtn task only) edge-detect for logging
    esp_bd_addr_t pendingPeerAddress = {0};
    esp_ble_addr_type_t pendingPeerAddrType = BLE_ADDR_TYPE_PUBLIC;

    static void copyBdAddr(esp_bd_addr_t dest, const esp_bd_addr_t src) {
        memcpy(dest, src, sizeof(esp_bd_addr_t));
    }

    static String formatBdAddr(const esp_bd_addr_t addr) {
        char buf[18];
        sprintf(buf, "%02X:%02X:%02X:%02X:%02X:%02X",
                addr[0], addr[1], addr[2], addr[3], addr[4], addr[5]);
        return String(buf);
    }

    // Diagnostic GAP handler: surfaces whether advertising actually started/stopped
    // at the controller and the result of connection-parameter negotiation. Runs
    // alongside the library's own GAP handler (BLEDevice chains m_customGapHandler).
    static void gapEventHandler(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t* param) {
        switch (event) {
            case ESP_GAP_BLE_ADV_START_COMPLETE_EVT:
                safeLogf("[BLE][GAP] adv start status=%d", param->adv_start_cmpl.status);
                break;
            case ESP_GAP_BLE_ADV_STOP_COMPLETE_EVT:
                safeLogf("[BLE][GAP] adv stop status=%d", param->adv_stop_cmpl.status);
                break;
            case ESP_GAP_BLE_UPDATE_CONN_PARAMS_EVT:
                safeLogf("[BLE][GAP] conn params updated status=%d",
                         param->update_conn_params.status);
                break;
            default:
                break;
        }
    }

public:
    // One-time setup: create the mutex once (it lives in our heap, not the BLE
    // stack, so it survives tearDown/bringUp cycles) then bring the stack up.
    void init() {
        if (!bleMutex) bleMutex = xSemaphoreCreateMutex();
        bringUp();
    }

    // (Re)build the entire BLE stack. Called from init() at boot and again from
    // AcousticTask::unloadModel() after a brushing session, once the model arena
    // has been freed. Idempotent guard: skip if already up. The callback objects
    // are function-local statics (constructed once, reused every bringUp) so
    // repeated cycles don't leak — BLEDevice::deinit frees the stack but not these
    // C++ objects.
    void bringUp() {
        if (started) return;
        safeLogf("[BLE] bringUp: building BLE stack | free heap %u B | max block %u B",
                 ESP.getFreeHeap(), ESP.getMaxAllocHeap());

        // Drain any stale connection-event flags from the previous lifecycle.
        connectPending = false;
        disconnectPending = false;
        peerPending = false;
        isBleConnected = false;
        sessionsNotifyEnabled = false;

        BLEDevice::init("Gramm");
        BLEDevice::setCustomGapHandler(gapEventHandler);
        pServer = BLEDevice::createServer();
        static BLECallbacks serverCallbacks;
        pServer->setCallbacks(&serverCallbacks);

        // Reserve enough attribute handles for the full characteristic set.
        // Default is 15, which silently drops chars past that point (the
        // ESP32 BLE stack creates the BLEService with a fixed handle pool).
        //
        //   Service decl:                       1
        //   Weights (WRITE):                    2
        //   Time (WRITE):                       2
        //   Sessions (READ+NOTIFY+CCCD):        3
        //   Loadcell (READ+NOTIFY+CCCD):        3
        //   Button (READ+NOTIFY+CCCD):          3
        //   Mic (READ+NOTIFY+CCCD):             3
        //   SaveSlot (WRITE):                   2
        //                                      ---
        //                                       19
        BLEService *pService = pServer->createService(BLEUUID(SERVICE_UUID), 30, 0);

        // Weights Config — WRITE-only. The device never reports its stored
        // calibration values back to the app: the only weight traffic is the
        // app writing a "calibrate slot N" signal, after which the device
        // captures the live load-cell reading into that slot. No READ property
        // and no seeded value, so there is nothing for the client to read back.
        BLECharacteristic *pWeightsChar = pService->createCharacteristic(
                                         CHAR_WEIGHTS_UUID,
                                         BLECharacteristic::PROPERTY_WRITE
                                       );
        static WeightsCallback weightsCb;
        pWeightsChar->setCallbacks(&weightsCb);

        // Time Config
        BLECharacteristic *pTimeChar = pService->createCharacteristic(
                                         CHAR_TIME_UUID,
                                         BLECharacteristic::PROPERTY_WRITE
                                       );
        static TimeCallback timeCb;
        pTimeChar->setCallbacks(&timeCb);

        // Sessions Dump. The CCCD callback flushes stored sessions the moment the
        // client subscribes (on connect/reconnect), so pending data is delivered.
        pSessionsChar = pService->createCharacteristic(
                                         CHAR_SESSIONS_UUID,
                                         BLECharacteristic::PROPERTY_READ |
                                         BLECharacteristic::PROPERTY_NOTIFY
                                       );
        BLE2902* sessionsCccd = new BLE2902();
        static SessionsCccdCallback sessionsCccdCb;
        sessionsCccd->setCallbacks(&sessionsCccdCb);
        pSessionsChar->addDescriptor(sessionsCccd);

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

        started = true;
        refreshSessionsValue();   // seed the readable value with any pending sessions
        safeLogf("[BLE] bringUp complete: stack resident | free heap %u B", ESP.getFreeHeap());

        // If we already know the phone (a session just ended), start reconnect
        // advertising so it re-attaches automatically — no button press needed.
        // First boot has no remembered peer; the user starts discovery via the
        // button hold instead.
        if (hasLastPeer) startReconnectAdvertising();
    }

    // Tear the entire BLE stack down and hand its heap back. Called on lift
    // (AcousticTask::loadModel) so the freed Bluedroid blocks coalesce into one
    // large contiguous region big enough for the 80 KB model arena — the ESP32
    // heap cannot compact live allocations, so freeing the fragmenter is the only
    // way to get a contiguous block. The phone disconnects for the duration of
    // the brushing session; nothing is lost (session results go to storage) and
    // bringUp() restores everything on return to HOME.
    void tearDown() {
        if (!started) return;
        safeLogf("[BLE] tearDown: freeing BLE stack | free heap %u B | max block %u B",
                 ESP.getFreeHeap(), ESP.getMaxAllocHeap());

        // Flip the gate and null the characteristic/server pointers under the
        // mutex so any concurrent notify*/update (which re-check `started` and the
        // pointer while holding the same mutex) can't touch freed BLE memory.
        if (bleMutex) xSemaphoreTake(bleMutex, portMAX_DELAY);
        started = false;
        isBleConnected = false;
        sessionsNotifyEnabled = false;
        pSessionsChar = nullptr;
        pLoadcellChar = nullptr;
        pButtonChar = nullptr;
        pMicChar = nullptr;
        pServer = nullptr;
        discovering = false;
        reconnecting = false;
        if (bleMutex) xSemaphoreGive(bleMutex);

        // Safe to deinit now: with `started` false, no other task will enter a
        // characteristic call. MUST be deinit(false), NOT deinit(true):
        //   - deinit(false) deinitialises Bluedroid + the BT controller (freeing
        //     their heap so it coalesces) AND sets the library's `initialized`
        //     flag back to false, so the next bringUp()'s BLEDevice::init()
        //     actually re-runs.
        //   - deinit(true) additionally calls esp_bt_controller_mem_release(),
        //     which PERMANENTLY releases the controller memory (can't re-init
        //     without a reboot) and — a library bug — leaves `initialized` true,
        //     so the next BLEDevice::init() silently no-ops and bringUp() never
        //     completes. That left the device unable to advertise/reconnect or
        //     start discovery after a session.
        BLEDevice::deinit(false);
        safeLogf("[BLE] tearDown complete: stack freed | free heap %u B | max block %u B",
                 ESP.getFreeHeap(), ESP.getMaxAllocHeap());
    }

    // notify* read the characteristic pointer ONLY after taking the mutex and
    // re-checking `started`, so they can never dereference a pointer tearDown()
    // is freeing on another task. The pre-mutex check is just a fast-path skip.
    void notifyLoadcell(float grams) {
        if (!started || !isBleConnected) return;
        if (xSemaphoreTake(bleMutex, pdMS_TO_TICKS(10)) != pdTRUE) return;
        if (started && pLoadcellChar) {
            pLoadcellChar->setValue((uint8_t*)&grams, sizeof(float));
            pLoadcellChar->notify();
        }
        xSemaphoreGive(bleMutex);
    }

    void notifyButton(bool pressed) {
        if (!started || !isBleConnected) return;
        if (xSemaphoreTake(bleMutex, pdMS_TO_TICKS(10)) != pdTRUE) return;
        if (started && pButtonChar) {
            uint8_t b = pressed ? 1 : 0;
            pButtonChar->setValue(&b, 1);
            pButtonChar->notify();
        }
        xSemaphoreGive(bleMutex);
    }

    void notifyMic(uint8_t value0to100) {
        if (!started || !isBleConnected) return;
        if (xSemaphoreTake(bleMutex, pdMS_TO_TICKS(10)) != pdTRUE) return;
        if (started && pMicChar) {
            pMicChar->setValue(&value0to100, 1);
            pMicChar->notify();
        }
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

    // Build the general, connectable advertisement payload. Flags 0x06 + name in
    // the main packet make it show up as a normal device for Windows/Chromium; the
    // 128-bit service UUID rides in the scan response so service-filtered scans
    // still match. setMin/MaxPreferred(0x06/0x12) advertise preferred connection
    // parameters — the standard fix for Chrome/iOS central GATT-connect failures.
    // `adv_type` (general vs directed) and interval are set by the callers below.
    void configureAdvData() {
        BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();

        BLEAdvertisementData oAdvertisementData;
        oAdvertisementData.setFlags(0x06); // General Discoverable | BR_EDR_NOT_SUPPORTED
        oAdvertisementData.setName("Gramm");
        oAdvertisementData.setAppearance(0x0000);
        pAdvertising->setAdvertisementData(oAdvertisementData);

        BLEAdvertisementData oScanResponseData;
        oScanResponseData.setCompleteServices(BLEUUID(SERVICE_UUID));
        pAdvertising->setScanResponseData(oScanResponseData);
        pAdvertising->setScanResponse(true);

        pAdvertising->setAdvertisementType(ADV_TYPE_IND); // connectable, undirected
        pAdvertising->setMinPreferred(0x06);
        pAdvertising->setMaxPreferred(0x12);
    }

    void startAdvertising() {
        if (!started) return;   // stack down (mid brushing session) — ignore button
        safeLog("[BLE] Starting discovery / advertising (20s window)");
        reconnecting = false;
        configureAdvData();
        BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
        pAdvertising->setMinInterval(DISCOVERY_ADV_MIN);
        pAdvertising->setMaxInterval(DISCOVERY_ADV_MAX);
        BLEDevice::startAdvertising();

        discovering = true;
        discoveryStartTime = millis();
    }

    // General connectable advertising resumed after a disconnect (or once the 20s
    // discovery window lapses) so any client — Chrome or the phone — can
    // re-discover and reconnect. Low duty cycle (~2s interval): keeps the device
    // findable without the discovery LED/timeout. General (not directed) so it
    // stays visible to a Web Bluetooth scan.
    void startReconnectAdvertising() {
        if (!started || isBleConnected) return;
        configureAdvData();
        BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
        pAdvertising->setMinInterval(RECONNECT_ADV_MIN);
        pAdvertising->setMaxInterval(RECONNECT_ADV_MAX);
        BLEDevice::startAdvertising();
        discovering = false;
        reconnecting = true;
        safeLog("[BLE] Reconnect advertising (general, connectable, ~150ms)");
    }

    void stopAdvertising() {
        if (!started) return;
        safeLog("[BLE] Stopping discovery / advertising");
        BLEDevice::stopAdvertising();
        discovering = false;
        reconnecting = false;
    }

    // ── Deferred connection-event hooks (called from the BLE callback context) ──
    // These do NO BLE/Serial work; they only set flags drained in update().
    void flagConnect()    { connectPending = true; }
    void flagDisconnect() { disconnectPending = true; }
    void setSessionsNotify(bool enabled) { sessionsNotifyEnabled = enabled; }
    void flagPeer(const esp_bd_addr_t addr, esp_ble_addr_type_t addrType) {
        copyBdAddr(pendingPeerAddress, addr);
        pendingPeerAddrType = addrType;
        peerPending = true;
    }

    void update() {
        if (!started) return;   // stack torn down during a brushing session
        // Drain connection events deferred out of the BLE host-task callback.
        if (connectPending) {
            connectPending = false;
            safeLogf("[BLE] Connected (GATT link established) | free heap %u B", ESP.getFreeHeap());
            stopAdvertising();
            // Make pending sessions readable immediately so the app can GET them
            // on connect even before/without enabling notifications.
            refreshSessionsValue();
            safeLogf("[BLE] Sessions readable: %u pending",
                     (unsigned)sessionStorage.getSessions().size());
        }
        if (peerPending) {
            peerPending = false;
            rememberPeer(pendingPeerAddress, pendingPeerAddrType);
        }
        if (disconnectPending) {
            disconnectPending = false;
            sessionsNotifyEnabled = false;   // client gone; re-arm on next subscribe
            safeLogf("[BLE] Disconnected | free heap %u B", ESP.getFreeHeap());
            startReconnectAdvertising();
        }
        // Surface whether the client actually subscribed to Sessions — the key
        // diagnostic for "data not reaching the app". ENABLED means delivery is
        // possible; if this never logs on (re)connect, the subscription isn't
        // reaching the device (e.g. a stale Web Bluetooth GATT cache).
        if (sessionsNotifyEnabled != prevNotifyEnabled) {
            prevNotifyEnabled = sessionsNotifyEnabled;
            size_t pending = sessionStorage.getSessions().size();
            safeLogf("[BLE] Sessions notify %s by client | %u pending",
                     sessionsNotifyEnabled ? "ENABLED" : "disabled", (unsigned)pending);
        }
        // While the client is subscribed, flush any stored sessions.
        // pushSessions() is a no-op once storage is empty, so this delivers
        // pending data once per (re)connection and retries if a notify dropped.
        if (sessionsNotifyEnabled && isBleConnected) {
            pushSessions();
        }

        // Discovery window lapsed with no connection → drop to low-duty general
        // reconnect advertising so the device stays discoverable (BLE_PROTOCOL.md
        // §Discovery: "after 20s ... 2s intervals for quick reconnection").
        if (discovering && millis() - discoveryStartTime >= DISCOVERY_WINDOW_MS) {
            safeLog("[BLE] Discovery timeout (20s) -> reconnect advertising");
            startReconnectAdvertising();
        }
    }

    bool isDiscovering() {
        return started && discovering;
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
    
    // Serialize all stored sessions to the device's "unixTime,dur,brush;" format.
    static String serializeSessions() {
        String out;
        for (auto& s : sessionStorage.getSessions()) {
            char buf[64];
            sprintf(buf, "%u,%u,%u;", s.unixTime, s.durationSec, s.brushingSec);
            out += buf;
        }
        return out;
    }

    // Keep the Sessions characteristic VALUE in sync with stored sessions so a
    // plain GATT READ returns them. This is the reliable delivery path: the app
    // reads it on connect, independent of notification subscription (which can be
    // flaky across the BLE teardown/rebuild we do each session). Safe to call on
    // connect and from bringUp.
    void refreshSessionsValue() {
        if (!started || !pSessionsChar) return;
        String out = serializeSessions();
        if (xSemaphoreTake(bleMutex, pdMS_TO_TICKS(10)) != pdTRUE) return;
        if (started && pSessionsChar) pSessionsChar->setValue(out.c_str());
        xSemaphoreGive(bleMutex);
    }

    void pushSessions() {
        if (!started || !isBleConnected) return;

        auto& sessions = sessionStorage.getSessions();
        if (sessions.empty()) return;

        String out = serializeSessions();

        if (xSemaphoreTake(bleMutex, pdMS_TO_TICKS(10)) != pdTRUE) return;
        if (started && pSessionsChar) {
            pSessionsChar->setValue(out.c_str());
            pSessionsChar->notify();
            safeLogf("[BLE] Sessions synced to app: %u session(s), %u bytes",
                     (unsigned)sessions.size(), (unsigned)out.length());
            // Clear them after sync
            sessionStorage.clearSessions();
        }
        xSemaphoreGive(bleMutex);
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

// These three run in the BLE host-task callback context. They MUST stay trivial:
// set the connection state + a flag, nothing more. Doing Serial logging or
// advertising start/stop here can stall the BLE stack during a central's connect
// window (notably Chrome, which is far less tolerant than nRF Connect). The real
// work happens in BLETask::update() on the SyncBtn task. Mirrors pendingSaveSlot.
inline void BLECallbacks::onConnect(BLEServer* pServer) {
    isBleConnected = true;
    bleTask.flagConnect();
}

inline void BLECallbacks::onConnect(BLEServer* pServer, esp_ble_gatts_cb_param_t* param) {
    (void)pServer;
    if (param) {
        bleTask.flagPeer(param->connect.remote_bda, param->connect.ble_addr_type);
    }
}

inline void BLECallbacks::onDisconnect(BLEServer* pServer) {
    isBleConnected = false;
    bleTask.flagDisconnect();
}

// Runs in the BLE callback context — keep it trivial (no Serial here). The CCCD
// value is 2 bytes; bit 0 of byte 0 = notifications enabled. update() watches the
// flag and flushes stored sessions while it is set.
inline void SessionsCccdCallback::onWrite(BLEDescriptor* pDescriptor) {
    uint8_t* val = pDescriptor->getValue();
    bool enabled = (pDescriptor->getLength() >= 1) && (val[0] & 0x01);
    bleTask.setSessionsNotify(enabled);
}

#endif // BLE_TASK_H