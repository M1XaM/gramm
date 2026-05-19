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

        currentSettings.weightEmpty = preferences.getFloat("w_empty", 0.0f);
        currentSettings.weightCup   = preferences.getFloat("w_cup",   0.0f);
        currentSettings.weightFull  = preferences.getFloat("w_full",  0.0f);
        currentSettings.isCalibrated = (currentSettings.weightEmpty > 1.0f &&
                                        currentSettings.weightCup   > 1.0f &&
                                        currentSettings.weightFull  > 1.0f);

        if (currentSettings.isCalibrated) {
            safeLogf("[SETTINGS] Weights loaded from NVS: E=%.1f C=%.1f F=%.1f",
                     currentSettings.weightEmpty,
                     currentSettings.weightCup,
                     currentSettings.weightFull);
        } else {
            safeLog("[SETTINGS] No valid calibration in NVS — waiting for mobile app setup");
        }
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