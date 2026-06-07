#ifndef SESSION_STORAGE_H
#define SESSION_STORAGE_H

#include <Arduino.h>
#include <Preferences.h>
#include <vector>
#include "logger.h"

struct SavedSession {
    uint32_t unixTime;
    uint32_t durationSec;
    uint32_t brushingSec;
};

class SessionStorage {
private:
    Preferences prefs;
    std::vector<SavedSession> sessions;
    uint32_t currentEpochSec = 0;
    unsigned long lastEpochUpdateMs = 0;

public:
    void init() {
        prefs.begin("sessions", false);
        // Start every boot with a clean slate: a fresh `make upload-main` reboots
        // the device, so wiping here means old sessions never carry over between
        // flashes/test runs. (Mirrors calibration, which is also session-only.)
        prefs.clear();
        sessions.clear();
        safeLog("[STORAGE] Sessions cleared on boot — starting fresh");
    }

    void setEpoch(uint32_t epochSec) {
        currentEpochSec = epochSec;
        lastEpochUpdateMs = millis();
        safeLogf("[STORAGE] Time synced: epoch=%u", currentEpochSec);
    }

    uint32_t getCurrentEpoch() {
        if (currentEpochSec == 0) return 0;
        return currentEpochSec + (millis() - lastEpochUpdateMs) / 1000;
    }

    void addSession(uint32_t durationSec, uint32_t brushingSec) {
        SavedSession s;
        s.unixTime = getCurrentEpoch();
        s.durationSec = durationSec;
        s.brushingSec = brushingSec;

        sessions.push_back(s);
        saveSessions();
        cleanOldSessions();
    }

    std::vector<SavedSession>& getSessions() {
        return sessions;
    }

    void clearSessions() {
        sessions.clear();
        saveSessions();
    }

private:
    void loadSessions() {
        size_t count = prefs.getUInt("count", 0);
        sessions.clear();
        for (size_t i = 0; i < count; i++) {
            char key[16];
            sprintf(key, "s_%zu", i);
            char data[32] = {0};
            if (prefs.getString(key, data, 32) > 0) {
                SavedSession s;
                if (sscanf(data, "%u,%u,%u", &s.unixTime, &s.durationSec, &s.brushingSec) == 3) {
                    sessions.push_back(s);
                }
            }
        }
    }

    void saveSessions() {
        prefs.putUInt("count", sessions.size());
        for (size_t i = 0; i < sessions.size(); i++) {
            char key[16];
            sprintf(key, "s_%zu", i);
            char data[32];
            sprintf(data, "%u,%u,%u", sessions[i].unixTime, sessions[i].durationSec, sessions[i].brushingSec);
            prefs.putString(key, data);
        }
    }

    void cleanOldSessions() {
        if (currentEpochSec == 0) return; // Time not set yet, can't clean safely
        uint32_t now = getCurrentEpoch();
        bool changed = false;
        
        for (auto it = sessions.begin(); it != sessions.end(); ) {
            // 7 days = 7 * 24 * 60 * 60 = 604800 seconds
            if (now > it->unixTime + 604800) {
                it = sessions.erase(it);
                changed = true;
            } else {
                ++it;
            }
        }
        
        if (changed) {
            saveSessions();
        }
    }
};

extern SessionStorage sessionStorage;

#endif // SESSION_STORAGE_H