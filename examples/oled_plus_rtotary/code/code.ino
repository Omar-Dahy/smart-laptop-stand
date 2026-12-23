#include <Wire.h>
#include <U8g2lib.h>

// OLED
#define SDA_PIN 21
#define SCL_PIN 17
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0);

// Rotary Encoder
#define ROT_A 33
#define ROT_B 32
#define ROT_BTN 27
volatile int encoderPos = 0;
int lastRotA = HIGH, lastRotB = HIGH;

// Extra Buttons
#define BTN1 34
#define BTN2 35

void IRAM_ATTR readEncoder() {
  int rotA = digitalRead(ROT_A);
  int rotB = digitalRead(ROT_B);
  if (rotA != lastRotA) encoderPos += (rotA == rotB) ? 1 : -1;
  lastRotA = rotA; lastRotB = rotB;
}

void setup() {
  Wire.begin(SDA_PIN, SCL_PIN); u8g2.begin();
  pinMode(ROT_A, INPUT_PULLUP); pinMode(ROT_B, INPUT_PULLUP); pinMode(ROT_BTN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ROT_A), readEncoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ROT_B), readEncoder, CHANGE);
  pinMode(BTN1, INPUT); pinMode(BTN2, INPUT);
}

void loop() {
  int rotBtn = digitalRead(ROT_BTN), b1 = digitalRead(BTN1), b2 = digitalRead(BTN2);
  u8g2.clearBuffer(); u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.setCursor(0, 12); u8g2.print("Rot Pos: "); u8g2.print(encoderPos);
  u8g2.setCursor(0, 24); u8g2.print("Rot Btn: "); u8g2.print(rotBtn ? "REL" : "P");
  u8g2.setCursor(0, 36); u8g2.print("BTN1: "); u8g2.print(b1 ? "REL" : "P");
  u8g2.setCursor(0, 48); u8g2.print("BTN2: "); u8g2.print(b2 ? "REL" : "P");
  u8g2.setCursor(0, 60); u8g2.print("Use this as 6-line test");
  u8g2.sendBuffer(); delay(50);
}
