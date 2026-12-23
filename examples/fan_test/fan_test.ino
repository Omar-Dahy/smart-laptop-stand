#include <Arduino.h>

// Fan settings
const int freq = 25000;   // 25 kHz
const int resolution = 8; // 8-bit PWM
// Fan pins
const int fanPins[] = {13, 14}; // Fan1, Fan2

void setFanSpeed(int fanNumber, int speedPercent) {
  // Sanity check
  if(fanNumber < 1 || fanNumber > 2) return;
  if(speedPercent < 0) speedPercent = 0;
  if(speedPercent > 100) speedPercent = 100;

  int dutyRaw = map(speedPercent, 0, 100, 0, 255);
  ledcAttach(fanPins[fanNumber - 1], freq, resolution);
  ledcWrite(fanPins[fanNumber - 1], dutyRaw);

  Serial.print("Fan "); Serial.print(fanNumber);
  Serial.print(" speed set to: "); Serial.print(speedPercent); Serial.println("%");
}

void setup() {
  Serial.begin(115200);
}

void loop() {
  // Example: Fan1 100%, Fan2 50%
  setFanSpeed(1, 100);
  setFanSpeed(2, 50);
  delay(5000);

  // Example: Fan1 70%, Fan2 30%
  setFanSpeed(1, 70);
  setFanSpeed(2, 30);
  delay(5000);
}
