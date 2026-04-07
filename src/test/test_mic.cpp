#include <Arduino.h>
#include "../config.h"
#include "../drivers/mic.h"
#include "../drivers/led.h"

Mic* mic;
Led* leds[6];
const uint8_t LED_PINS[] = { LED1_PIN, LED2_PIN, LED3_PIN, LED4_PIN, LED5_PIN, LED6_PIN };

// We want to record 5 seconds at 16000Hz (16-bit Mono)
// Math: 5 seconds * 16,000 samples/sec * 2 bytes/sample = 160,000 bytes.
// Since 160KB allocated in one chunk can fail due to RAM fragmentation,
// we break it into 10 smaller buffers of 16KB each.
#define NUM_BUFFERS 10
#define BUF_SIZE 16000 
uint8_t* buffers[NUM_BUFFERS];

void setup() {
    Serial.begin(115200);
    // Wait slightly to ensure PC serial monitor connects
    delay(1000); 
    
    Serial.println("Starting Microphone Test...");
    
    // Initialize LEDs
    for (int i = 0; i < 6; i++) {
        leds[i] = new Led(LED_PINS[i]);
        leds[i]->init();
    }

    // Attempt memory allocation before starting
    Serial.println("Allocating recording memory (160KB)...");
    for (int i = 0; i < NUM_BUFFERS; i++) {
        buffers[i] = (uint8_t*)malloc(BUF_SIZE);
        if (!buffers[i]) {
            Serial.println("Memory Allocation Failed! ESP32 ran out of RAM.");
            while (true) delay(1000); // Halt
        }
    }
    
    mic = new Mic();
    mic->init();
    
    Serial.println("Initialization complete! Waiting 1 second before starting...");
    delay(1000);
    
    Serial.println("---START_RECORDING---");
    
    // Turn ON all LEDs to indicate recording status
    for (int i = 0; i < 6; i++) {
        leds[i]->turnOn();
    }

    // Record into RAM as fast as possible to avoid missing audio samples
    for (int i = 0; i < NUM_BUFFERS; i++) {
        mic->readChunk((char*)buffers[i], BUF_SIZE);
    }
    
    // Turn OFF all LEDs to indicate recording finished
    for (int i = 0; i < 6; i++) {
        leds[i]->turnOff();
    }

    Serial.println("Recording finished! Streaming audio to PC...");
    delay(500); // Small breath for serial reliability
    
    // Dump out over serial. We format this exactly so a Python script can read it on your PC
    Serial.println("---AUDIO_START---");
    
    int bytes_in_line = 0;
    for (int i = 0; i < NUM_BUFFERS; i++) {
        for (int j = 0; j < BUF_SIZE; j++) {
            if (buffers[i][j] < 0x10) {
                Serial.print("0"); // Pad with leading zero
            }
            Serial.print(buffers[i][j], HEX);
            
            bytes_in_line++;
            if (bytes_in_line >= 32) { // 32 bytes per line to prevent Serial buffer overflow
                Serial.println();
                bytes_in_line = 0;
            }
        }
    }
    if (bytes_in_line > 0) Serial.println(); // Final newline
    
    Serial.println("---AUDIO_END---");
    Serial.println("All data streamed. Restart ESP32 (EN button) to record again.");
}

void loop() {
    delay(1000); // Do nothing, execution is over
}