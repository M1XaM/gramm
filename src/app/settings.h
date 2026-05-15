#ifndef SETTINGS_H
#define SETTINGS_H

#include <Arduino.h>
#include <Preferences.h>

struct AppSettings {
    float weightEmpty;
    float weightCup;
    float weightFull;
    bool isCalibrated;
};

class SettingsManager {
private:
    Preferences preferences;
    AppSettings currentSettings;

public:
    void init() {
        preferences.begin("gramm", false);
        // Start every boot with all weight slots at 0. Any values previously
        // persisted to NVS are intentionally ignored — the client must re-save
        // calibration each session via the Save Slot characteristic.
        currentSettings.weightEmpty = 0.0f;
        currentSettings.weightCup = 0.0f;
        currentSettings.weightFull = 0.0f;
        currentSettings.isCalibrated = false;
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
        currentSettings.isCalibrated = true;

        preferences.putFloat("w_empty", wEmpty);
        preferences.putFloat("w_cup", wCup);
        preferences.putFloat("w_full", wFull);
        preferences.putBool("calibrated", true);
    }

    float getLiftThreshold() {
        // If the weight drops significantly below the full weight (cup + toothbrush)
        // towards the cup-only weight, it means lifted.
        // Threshold could be the midpoint between cup and full.
        return (currentSettings.weightCup + currentSettings.weightFull) / 2.0f;
    }
    
    float getHomeThreshold() {
        // A bit of hysteresis for putting it back
        return currentSettings.weightFull > 0 ? currentSettings.weightFull * 0.9f : 45.0f; 
    }
};

extern SettingsManager settingsManager;

#endif // SETTINGS_H