#ifndef FAN_CONTROLLER_H
#define FAN_CONTROLLER_H

#include <Arduino.h>
#include "../../config/config.h"

/**
 * @brief Controls PWM fan speed based on temperature or manual input
 */
class FanController {
public:
    /**
     * @brief Constructor
     */
    FanController();

    /**
     * @brief Initialize fan PWM channels
     */
    void begin();

    /**
     * @brief Set fan speed manually
     * @param fanNumber Fan number (1 or 2)
     * @param speedPercent Speed as percentage (0-100)
     */
    void setSpeed(int fanNumber, int speedPercent);

    /**
     * @brief Get current fan speed
     * @param fanNumber Fan number (1 or 2)
     * @return Current speed percentage
     */
    int getSpeed(int fanNumber);

    /**
     * @brief Update fans based on temperature (automatic mode)
     * @param temp1 Temperature from sensor 1
     * @param temp2 Temperature from sensor 2
     */
    void updateAutomatic(float temp1, float temp2);

    /**
     * @brief Convert temperature to fan speed
     * @param temp Temperature in Celsius
     * @return Speed percentage (0-100)
     */
    uint8_t tempToSpeed(float temp);

    /**
     * @brief Set/get changed flags
     */
    void setFan1Changed(bool changed);
    void setFan2Changed(bool changed);
    bool isFan1Changed();
    bool isFan2Changed();

    /**
     * @brief Set/get automatic mode
     */
    void setAutoMode(bool enabled);
    bool isAutoMode();

private:
    const int fanPins[2] = {13, 14};  // Fan1, Fan2 GPIO pins
    int fan1Speed;                     // Fan 1 speed (0-100%)
    int fan2Speed;                     // Fan 2 speed (0-100%)
    bool fan1Changed;                  // Flag: fan 1 speed changed
    bool fan2Changed;                  // Flag: fan 2 speed changed
    bool autoMode;                     // Automatic control enabled
};

#endif // FAN_CONTROLLER_H
