#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// --- HX711 Load Cell ---
#define HX711_SCK_PIN 18
#define HX711_DT_PIN 21

// --- INMP441 Microphone (I2S) ---
#define MIC_I2S_SD_PIN 17
#define MIC_I2S_WS_PIN 4
#define MIC_I2S_BCK_PIN 15

// --- User Input (Button) ---
#define BUTTON_PIN 23
#define BUTTON_ACTIVE_LOW 1

// --- Visual Output (LED) ---
#define LED_PIN 22

#define LIFT_THRESHOLD_GRAMS 5.0f

#endif // CONFIG_H
