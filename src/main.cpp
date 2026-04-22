#include <Arduino.h>
#include "config.h"

// Pulling in Mocks for initial development
#include "test/mocks/mock_button.h"
#include "test/mocks/mock_led.h"
#include "test/mocks/mock_mic.h"
#include "test/mocks/mock_load_cell.h"
#include "app/state_machine.h"
#include "app/feedback_task.h"

IButton* userButton;
ILed* statusLeds[6];
IMic* recorder;
ILoadCell* scale;

volatile BrushState currentState = HOME;
StateMachine* stateMachine;
FeedbackTask* feedbackTask;

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println(" --- Gramm System [MOCK MODE] --- ");

    // Initialize Mocks
    userButton = new MockButton();
    userButton->init();

    // Mapping LEDs
    statusLeds[0] = new MockLed(LED1_PIN);
    statusLeds[1] = new MockLed(LED2_PIN);
    statusLeds[2] = new MockLed(LED3_PIN);
    statusLeds[3] = new MockLed(LED4_PIN);
    statusLeds[4] = new MockLed(LED5_PIN);
    statusLeds[5] = new MockLed(LED6_PIN);

    for(int i = 0; i < 6; i++) {
        statusLeds[i]->init();
    }

    recorder = new MockMic();
    recorder->init();

    scale = new MockLoadCell();
    scale->init();

    stateMachine = new StateMachine(scale);
    feedbackTask = new FeedbackTask(statusLeds, 6);

    Serial.println("Mock system setup complete. Ready for app logic development.");
}

void loop() {
    stateMachine->update();
    feedbackTask->update();

    delay(100);
}
