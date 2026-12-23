#ifndef PINS_H
#define PINS_H

// ===== SD Card Pins =====
#define SD_CS 5
#define SD_MOSI 23
#define SD_MISO 19
#define SD_SCK 18

// ===== I2S Audio Pins =====
#define I2S_DOUT 22
#define I2S_BCLK 26
#define I2S_LRC 25
#define I2S_PORT I2S_NUM_0

// ===== OLED Display Pins =====
#define OLED_SDA 21
#define OLED_SCL 17

// ===== Rotary Encoder Pins =====
#define ROT_A 32        // Rotary encoder pin A
#define ROT_B 33        // Rotary encoder pin B
#define ROT_BTN 27      // Rotary encoder button (page switch)
#define ROT_CON 35      // Confirm button
#define ROT_BAK 34      // Back button (pause/resume and next track)

// ===== LED Strip Pin =====
#define LED_PIN 4

// ===== Temperature Sensor Pin =====
#define ONE_WIRE_BUS 16

// ===== Fan Control Pins =====
// Defined as array in FanController

#endif // PINS_H
