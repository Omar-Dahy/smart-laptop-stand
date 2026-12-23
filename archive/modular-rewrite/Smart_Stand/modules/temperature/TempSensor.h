#ifndef TEMP_SENSOR_H
#define TEMP_SENSOR_H

#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "../../config/pins.h"

/**
 * @brief Manages temperature sensor readings
 */
class TempSensor {
public:
    /**
     * @brief Constructor
     */
    TempSensor();

    /**
     * @brief Initialize temperature sensors
     */
    void begin();

    /**
     * @brief Read temperature from sensors
     */
    void update();

    /**
     * @brief Get temperature from sensor 1
     * @return Temperature in Celsius
     */
    float getTemp1();

    /**
     * @brief Get temperature from sensor 2
     * @return Temperature in Celsius
     */
    float getTemp2();

private:
    OneWire oneWire;                    // OneWire bus instance
    DallasTemperature sensors;          // Dallas temperature sensor library
    float temp1;                        // Temperature sensor 1 reading
    float temp2;                        // Temperature sensor 2 reading
};

#endif // TEMP_SENSOR_H
