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
ILed* statusLed;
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

    // Mapping LED
    statusLed = new MockLed(LED_PIN);
    statusLed->init();

    recorder = new MockMic();
    recorder->init();

    scale = new MockLoadCell();
    scale->init();

    stateMachine = new StateMachine(scale);
    feedbackTask = new FeedbackTask(statusLed);

    Serial.println("Mock system setup complete. Ready for app logic development.");
}

void loop() {
    stateMachine->update();
    feedbackTask->update();
    delay(100);
}
