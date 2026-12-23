#include "InputHandler.h"

// Static member initialization
volatile int8_t InputHandler::encoderDir = 0;
volatile int InputHandler::lastRotA = HIGH;
volatile int InputHandler::lastRotB = HIGH;

InputHandler::InputHandler()
    : lastPageButtonState(HIGH), lastConfirmButtonState(HIGH),
      lastBackButtonState(HIGH), backButtonPressTime(0) {}

void InputHandler::begin() {
    // Configure input pins
    pinMode(ROT_A, INPUT_PULLUP);
    pinMode(ROT_B, INPUT_PULLUP);
    pinMode(ROT_BTN, INPUT_PULLUP);
    pinMode(ROT_CON, INPUT);
    pinMode(ROT_BAK, INPUT);

    // Attach interrupts for rotary encoder
    attachInterrupt(digitalPinToInterrupt(ROT_A), readEncoderISR, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ROT_B), readEncoderISR, CHANGE);
}

void IRAM_ATTR InputHandler::readEncoderISR() {
    int rotA = digitalRead(ROT_A);
    int rotB = digitalRead(ROT_B);

    // Detect rotation direction
    if (rotA != lastRotA) {
        encoderDir = (rotA == rotB) ? 1 : -1;
    }

    lastRotA = rotA;
    lastRotB = rotB;
}

int8_t InputHandler::processEncoder() {
    if (encoderDir != 0) {
        int8_t dir = encoderDir;
        encoderDir = 0;  // Reset immediately
        return dir;
    }
    return 0;
}

bool InputHandler::isPageButtonPressed() {
    int btn = digitalRead(ROT_BTN);

    // Detect falling edge (button press)
    if (btn == LOW && lastPageButtonState == HIGH) {
        lastPageButtonState = btn;
        delay(150);  // Simple debounce
        return true;
    }

    lastPageButtonState = btn;
    return false;
}

bool InputHandler::isConfirmButtonPressed() {
    int btn = digitalRead(ROT_CON);

    // Detect falling edge (button press)
    if (btn == LOW && lastConfirmButtonState == HIGH) {
        lastConfirmButtonState = btn;
        delay(150);  // Simple debounce
        return true;
    }

    lastConfirmButtonState = btn;
    return false;
}

bool InputHandler::isBackButtonReleased(bool &isLongPress) {
    int btn = digitalRead(ROT_BAK);
    unsigned long now = millis();

    // Record press time on falling edge
    if (btn == LOW && lastBackButtonState == HIGH) {
        backButtonPressTime = now;
    }

    // Detect release and measure hold duration
    if (btn == HIGH && lastBackButtonState == LOW) {
        unsigned long holdTime = now - backButtonPressTime;

        // Determine if long press (>= 800ms)
        isLongPress = (holdTime >= 800);

        lastBackButtonState = btn;
        delay(150);  // Debounce
        return true;
    }

    lastBackButtonState = btn;
    return false;
}

void InputHandler::resetEncoder() {
    encoderDir = 0;
}
