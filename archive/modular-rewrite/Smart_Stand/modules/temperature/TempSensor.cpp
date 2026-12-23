#include "TempSensor.h"

TempSensor::TempSensor()
    : oneWire(ONE_WIRE_BUS), sensors(&oneWire), temp1(20), temp2(20) {}

void TempSensor::begin() {
    sensors.begin();
}

void TempSensor::update() {
    // Request temperature readings from all sensors
    sensors.requestTemperatures();

    // Read temperatures by index
    temp1 = sensors.getTempCByIndex(0);
    temp2 = sensors.getTempCByIndex(1);

    // Check for disconnected sensors
    if (temp1 == DEVICE_DISCONNECTED_C) {
        temp1 = DEVICE_DISCONNECTED_C;
    }
    if (temp2 == DEVICE_DISCONNECTED_C) {
        temp2 = DEVICE_DISCONNECTED_C;
    }
}

float TempSensor::getTemp1() {
    return temp1;
}

float TempSensor::getTemp2() {
    return temp2;
}
