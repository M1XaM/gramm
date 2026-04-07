#include <Arduino.h>
#include "../config.h"
#include "../drivers/button.h"
#include "../drivers/led.h"

// Button variable
Button* button;

// LED variables defined separately
Led* led1;
Led* led2;
Led* led3;
Led* led4;
Led* led5;
Led* led6;

void setup() {
    Serial.begin(115200);
    Serial.println("Starting Button Test (Using Config)...");

    // Initialize button
    button = new Button(BUTTON_PIN);
    button->init();

    // Initialize each LED separately using config.h pins
    led1 = new Led(LED1_PIN); led1->init();
    led2 = new Led(LED2_PIN); led2->init();
    led3 = new Led(LED3_PIN); led3->init();
    led4 = new Led(LED4_PIN); led4->init();
    led5 = new Led(LED5_PIN); led5->init();
    led6 = new Led(LED6_PIN); led6->init();
}

void loop() {
    if (button->isPressed()) {
        Serial.println("Button is PRESSED - turning LEDs ON");
        
        // Power them all on when button is pressed, 
        // but since they are separate variables, you could easily just do led1->turnOn(); elsewhere.
        led1->turnOn();
        led2->turnOn();
        led3->turnOn();
        led4->turnOn();
        led5->turnOn();
        led6->turnOn();
    } else {
        // Serial.println("Button is RELEASED - turning LEDs OFF");
        led1->turnOff();
        led2->turnOff();
        led3->turnOff();
        led4->turnOff();
        led5->turnOff();
        led6->turnOff();
    }
    
    delay(50); // Small debounce/delay
}