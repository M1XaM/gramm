#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// --- HX711 Load Cell ---
#define HX711_DT_PIN 16
#define HX711_SCK_PIN 4

// --- INMP441 Microphone (I2S) ---
#define MIC_I2S_BCK_PIN 14
#define MIC_I2S_WS_PIN 15
#define MIC_I2S_SD_PIN 32

// --- User Input (Button) ---
#define BUTTON_PIN 13

// --- Visual Output (LEDs) ---
#define LED1_PIN 18
#define LED2_PIN 19
#define LED3_PIN 21
#define LED4_PIN 22
#define LED5_PIN 23
#define LED6_PIN 25

#define LIFT_THRESHOLD_GRAMS 5.0f

#endif // CONFIG_H
