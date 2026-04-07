#include <Arduino.h>
#include "../config.h"
#include "../drivers/led.h"

// LED variables separate to control each one individually
Led* led1;
Led* led2;
Led* led3;
Led* led4;
Led* led5;
Led* led6;

void setup() {
    Serial.begin(115200);
    Serial.println("Starting LED Test (Using Config) - Turning all LEDs ON.");

    // Initialize each LED using pins from config.h
    led1 = new Led(LED1_PIN); led1->init();
    led2 = new Led(LED2_PIN); led2->init();
    led3 = new Led(LED3_PIN); led3->init();
    led4 = new Led(LED4_PIN); led4->init();
    led5 = new Led(LED5_PIN); led5->init();
    led6 = new Led(LED6_PIN); led6->init();

    // Turn them all on immediately
    led1->turnOn();
    led2->turnOn();
    led3->turnOn();
    led4->turnOn();
    led5->turnOn();
    led6->turnOn();

    Serial.println("All LEDs have been commanded ON.");
}

void loop() {
    delay(1000); // Do nothing, just keep the ESP32 alive
}
