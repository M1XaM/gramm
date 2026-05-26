#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>

struct AppSettings {
    float weightEmpty;
    float weightCup;
    float weightFull;
    bool isCalibrated;
};

class SettingsManager {
private:
    AppSettings currentSettings;

public:
    void init() {
        // Calibration is intentionally NOT persisted across reboots: the user
        // must set Empty/Cup/Full from the mobile app on every boot. Weights
        // live in RAM only and survive as long as the device stays powered.
        currentSettings.weightEmpty  = 0.0f;
        currentSettings.weightCup    = 0.0f;
        currentSettings.weightFull   = 0.0f;
        currentSettings.isCalibrated = false;
        safeLog("[SETTINGS] Calibration cleared on boot — waiting for mobile app setup");
    }

    AppSettings getSettings() {
        return currentSettings;
    }

    bool isCalibrated() {
        return currentSettings.isCalibrated;
    }

    void updateWeights(float wEmpty, float wCup, float wFull) {
        currentSettings.weightEmpty = wEmpty;
        currentSettings.weightCup = wCup;
        currentSettings.weightFull = wFull;
        // All three slots must carry a real reading before state transitions are allowed
        currentSettings.isCalibrated = (wEmpty > 1.0f && wCup > 1.0f && wFull > 1.0f);
    }

    float getLiftThreshold() {
        // Upper edge of the "lifted" band. Below this (toward the cup-only
        // weight) the toothbrush has been taken out of the cup. Midpoint
        // between cup and full gives each weight a tolerant acceptance range.
        return (currentSettings.weightCup + currentSettings.weightFull) / 2.0f;
    }

    float getCupFloorThreshold() {
        // Lower edge of the "lifted" band. Readings below this mean the cup
        // itself is gone (empty holder, or a freshly tared sensor at boot) —
        // which is NOT a toothbrush lift and must never start a session.
        return (currentSettings.weightEmpty + currentSettings.weightCup) / 2.0f;
    }

    float getHomeThreshold() {
        // A bit of hysteresis for putting it back
        return currentSettings.weightFull > 0 ? currentSettings.weightFull * 0.9f : 45.0f; 
    }
};

extern SettingsManager settingsManager;

#endif // SETTINGS_H