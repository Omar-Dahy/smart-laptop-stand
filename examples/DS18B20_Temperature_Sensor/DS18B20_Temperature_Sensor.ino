#include <OneWire.h>
#include <DallasTemperature.h>

#define ONE_WIRE_BUS 16

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

void setup(void)
{
  Serial.begin(115200);
  Serial.println("2x DS18B20 on GPIO16");

  sensors.begin();

  Serial.print("Found devices: ");
  Serial.println(sensors.getDeviceCount());
}

void loop(void)
{
  sensors.requestTemperatures();

  float temp1 = sensors.getTempCByIndex(0);
  float temp2 = sensors.getTempCByIndex(1);

  if (temp1 != DEVICE_DISCONNECTED_C) {
    Serial.print("Sensor 1: ");
    Serial.print(temp1);
    Serial.println(" °C");
  } else {
    Serial.println("Sensor 1 Error");
  }

  if (temp2 != DEVICE_DISCONNECTED_C) {
    Serial.print("Sensor 2: ");
    Serial.print(temp2);
    Serial.println(" °C");
  } else {
    Serial.println("Sensor 2 Error");
  }

  Serial.println("----------------------");

  delay(1000);
}
