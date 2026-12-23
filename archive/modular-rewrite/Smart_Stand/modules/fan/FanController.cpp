#include "FanController.h"

FanController::FanController()
    : fan1Speed(50), fan2Speed(0), fan1Changed(false),
      fan2Changed(false), autoMode(false) {}

void FanController::begin() {
    // Initialize PWM for both fans
    setSpeed(1, fan1Speed);
    setSpeed(2, fan2Speed);
}

void FanController::setSpeed(int fanNumber, int speedPercent) {
    // Validate fan number
    if (fanNumber < 1 || fanNumber > 2) return;

    // Constrain speed to valid range
    speedPercent = constrain(speedPercent, 0, 100);

    // Map percentage to PWM duty cycle (0-255)
    int dutyRaw = map(speedPercent, 0, 100, 0, 255);

    // Attach and write PWM
    ledcAttach(fanPins[fanNumber - 1], FAN_PWM_FREQ, FAN_PWM_RESOLUTION);
    ledcWrite(fanPins[fanNumber - 1], dutyRaw);

    // Store current speed
    if (fanNumber == 1) fan1Speed = speedPercent;
    else fan2Speed = speedPercent;
}

int FanController::getSpeed(int fanNumber) {
    if (fanNumber == 1) return fan1Speed;
    if (fanNumber == 2) return fan2Speed;
    return 0;
}

void FanController::updateAutomatic(float temp1, float temp2) {
    // Calculate fan speeds based on temperature
    uint8_t fan1Speed = tempToSpeed(temp1);
    uint8_t fan2Speed = tempToSpeed(temp2);

    // Apply speeds to fans
    setSpeed(1, fan1Speed);
    setSpeed(2, fan2Speed);
}

uint8_t FanController::tempToSpeed(float temp) {
    // Temperature-based fan curve
    if (temp < 35.0) {
        return 0;        // OFF below 35°C
    }
    else if (temp < 45.0) {
        return 30;       // 30% between 35-45°C
    }
    else if (temp < 55.0) {
        return 60;       // 60% between 45-55°C
    }
    else if (temp < 65.0) {
        return 100;      // 100% between 55-65°C
    }
    else {
        return 100;      // Max above 65°C
    }
}

void FanController::setFan1Changed(bool changed) {
    fan1Changed = changed;
}

void FanController::setFan2Changed(bool changed) {
    fan2Changed = changed;
}

bool FanController::isFan1Changed() {
    return fan1Changed;
}

bool FanController::isFan2Changed() {
    return fan2Changed;
}

void FanController::setAutoMode(bool enabled) {
    autoMode = enabled;
}

bool FanController::isAutoMode() {
    return autoMode;
}
