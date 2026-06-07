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

// --- Brushing goal ---
// Total target brushing time for ONE session, in seconds. Change this single
// value to retune the whole experience — the LED paces you through four equal
// quarters of it: a 5-blink burst at each 1/4, 2/4, 3/4 mark, then a continuous
// blink once the full goal is reached (until you put the brush back).
//   120 = 2 minutes  -> bursts at 30s / 60s / 90s, solid at 120s
//    60 = 1 minute    -> bursts at 15s / 30s / 45s, solid at 60s
#define BRUSHING_GOAL_SECONDS 120

#endif // CONFIG_H
