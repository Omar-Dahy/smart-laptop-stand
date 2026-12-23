#define FASTLED_RMT5_EXPERIMENTAL 1

#include <FastLED.h>
#include <WiFi.h>
#include <WebServer.h>
#include <SPI.h>
#include <SD.h>
#include <driver/i2s.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <Preferences.h>
#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// ===== Project Headers =====
#include "config/config.h"
#include "config/pins.h"
#include "utils/Timer.h"
#include "utils/Constants.h"
#include "modules/storage/SDManager.h"
#include "modules/audio/AudioPlayer.h"
#include "modules/temperature/TempSensor.h"
#include "modules/fan/FanController.h"
#include "modules/led/LEDController.h"
#include "modules/input/InputHandler.h"
#include "modules/display/DisplayManager.h"
#include "modules/web/WebServer.h"

// ===== Global Module Instances =====
SDManager sdManager;
AudioPlayer audioPlayer;
TempSensor tempSensor;
FanController fanController;
LEDController ledController;
InputHandler inputHandler;
DisplayManager displayManager;
WebServerManager webServer(&audioPlayer, &sdManager);

// ===== Preferences =====
Preferences prefs;

// ===== UI State Variables =====
int currentPage = 1;              // Current page (1=SD list, 2=Fans, 3=LEDs)
int currentIndex = 0;             // Selected item index
int listOffset = 0;               // Scroll offset for lists
bool selectionModeActive = false; // Selection mode flag
int volume = 50;                  // Audio volume (0-100)
int pageTwoValue = 50;            // Page 2 rotary value
int lastpageTwoValue = 0;         // Previous page 2 value
int btnConPressCount = 0;         // Confirm button press counter
int pg3_step = 0;                 // Page 3 step (0=effects, 1=colors)
int indx_effect = 0;              // Selected effect index
int indx_color = 0;               // Selected color index

// ===== Timers =====
Timer temp_Timer = {0, 1000};     // Temperature update timer (1 second)

// ===== Function Prototypes =====
void handleConfirmButton();
void handleBackButton();
void playNextTrack();
void saveVolume();

/**
 * @brief Arduino setup function - runs once at startup
 */
void setup() {
    Serial.begin(115200);

    // ===== Initialize LED Strip =====
    ledController.begin();

    // ===== Initialize Preferences =====
    prefs.begin("audio", false);
    volume = prefs.getInt("vol", 50);  // Load saved volume (default 50)
    volume = constrain(volume, 0, 100);

    // ===== Initialize SPI for SD Card =====
    SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);

    // ===== Initialize SD Card with Retries =====
    int attempts = 0;
    while (!SD.begin(SD_CS, SPI, 12000000) && attempts < 3) {
        delay(500);
        attempts++;
    }

    if (attempts >= 3) {
        Serial.println("SD Card initialization failed!");
        while (1);  // Halt if SD card fails
    }

    pinMode(SD_CS, OUTPUT);
    digitalWrite(SD_CS, HIGH);

    // ===== Scan SD Card for WAV Files =====
    sdManager.scanWavFiles();

    // ===== Initialize WiFi Access Point =====
    webServer.begin();

    // ===== Initialize Audio System =====
    audioPlayer.begin();
    audioPlayer.setVolume(volume);

    // ===== Initialize Display =====
    displayManager.begin();

    // ===== Initialize Input Handler =====
    inputHandler.begin();

    // ===== Initialize Fan Controller =====
    fanController.begin();

    // ===== Initialize Temperature Sensors =====
    tempSensor.begin();
}

/**
 * @brief Arduino main loop - runs continuously
 */
void loop() {
    // ===== Handle Web Server Requests =====
    webServer.handleClient();

    // ===== Process Rotary Encoder Input =====
    int8_t encoderDir = inputHandler.processEncoder();

    if (encoderDir != 0) {
        // Page 2: Fan control
        if (currentPage == 2) {
            fanController.setFan1Changed(true);
            fanController.setFan2Changed(true);
            pageTwoValue += encoderDir;
            pageTwoValue = constrain(pageTwoValue, -100, 100);
        }
        // Page 3: LED control
        else if (currentPage == 3) {
            if (pg3_step == 0) {
                // Effect selection (first 4 items)
                currentIndex += encoderDir;
                currentIndex = constrain(currentIndex, 0, 3);
            }
            else if (pg3_step == 1) {
                // Color selection (items 4 onwards)
                currentIndex += encoderDir;
                currentIndex = constrain(currentIndex, 4, colorCount - 1);

                // Update scroll offset
                if (currentIndex >= listOffset + 5) listOffset = currentIndex - 4;
                if (currentIndex < listOffset) listOffset = currentIndex;
            }
        }
        // Page 1: Volume or file selection
        else if (!selectionModeActive) {
            // Volume control
            volume += encoderDir * 2;
            volume = constrain(volume, 0, 100);
            audioPlayer.setVolume(volume);
        }
        else {
            // File selection
            currentIndex += encoderDir;
            currentIndex = constrain(currentIndex, 0, sdManager.getWavCount() - 1);

            // Update scroll offset
            if (currentIndex >= listOffset + 5) listOffset = currentIndex - 4;
            if (currentIndex < listOffset) listOffset = currentIndex;
        }
    }

    // ===== Handle Button Inputs =====
    handleBackButton();
    handleConfirmButton();

    // ===== Handle Audio Playback =====
    audioPlayer.handlePlayback();

    // ===== Handle Page Switching (ROT_BTN) =====
    if (inputHandler.isPageButtonPressed()) {
        currentPage++;
        if (currentPage > 3) currentPage = 1;  // Wrap to page 1
        selectionModeActive = false;           // Reset selection mode
    }

    // ===== Update Temperature Readings =====
    if (isReady(temp_Timer)) {
        tempSensor.update();
    }

    // ===== Update Fans (Automatic Mode) =====
    if (fanController.isAutoMode()) {
        fanController.updateAutomatic(tempSensor.getTemp1(), tempSensor.getTemp1());
    }

    // ===== Update LED Effects =====
    if (indx_effect == 1) {
        // Rainbow effect
        ledController.update(COLOR_WHITE, EFFECT_RAINBOW, DEFAULT_BRIGHTNESS);
    }
    else if (indx_effect == 2) {
        // Blink effect
        ledController.update(ledController.getCurrentColor(), EFFECT_BLINK, DEFAULT_BRIGHTNESS);
    }
    else if (indx_effect == 3) {
        // Wipe effect
        ledController.update(ledController.getCurrentColor(), EFFECT_WIPE, DEFAULT_BRIGHTNESS);
    }

    // ===== Update OLED Display =====
    displayManager.clear();

    switch (currentPage) {
        case 1:
            // SD Card file list page
            displayManager.displaySDList(
                sdManager.getWavFiles(),
                sdManager.getWavCount(),
                currentIndex,
                listOffset,
                volume,
                tempSensor.getTemp1(),
                tempSensor.getTemp2(),
                selectionModeActive
            );
            break;

        case 2:
            // Fan control page
            displayManager.displayPageTwo(
                fanController.getSpeed(1),
                fanController.getSpeed(2),
                fanController.isAutoMode(),
                btnConPressCount
            );
            break;

        case 3:
            // LED control page
            displayManager.displayPageThree(
                currentIndex,
                listOffset,
                pg3_step,
                selectionModeActive
            );
            break;
    }

    displayManager.show();

    // ===== Save Volume to Preferences =====
    saveVolume();
}

/**
 * @brief Handle confirm button (ROT_CON) presses
 */
void handleConfirmButton() {
    if (!inputHandler.isConfirmButtonPressed()) return;

    // ===== Page 1: SD File Selection =====
    if (currentPage == 1 && sdManager.getWavCount() > 0) {
        if (!selectionModeActive) {
            // Enter selection mode
            selectionModeActive = true;
        } else {
            // Play selected file
            String selectedFile = "/" + sdManager.getWavFiles()[currentIndex];
            audioPlayer.play(selectedFile);
            selectionModeActive = false;
        }
    }

    // ===== Page 2: Fan Control =====
    else if (currentPage == 2) {
        btnConPressCount++;

        // Reset after 4 presses
        if (btnConPressCount >= 4) {
            btnConPressCount = 0;
            pageTwoValue = 0;
            lastpageTwoValue = 0;
        }

        // Handle auto mode toggle (press 1)
        if (btnConPressCount == 1) {
            if (lastpageTwoValue > pageTwoValue) {
                fanController.setAutoMode(true);
                lastpageTwoValue = pageTwoValue;
            }
            else if (lastpageTwoValue < pageTwoValue) {
                fanController.setAutoMode(false);
                lastpageTwoValue = pageTwoValue;
            }
            pageTwoValue = 0;
        }

        // Handle fan 1 adjustment (press 2)
        if (btnConPressCount == 2 && fanController.isFan1Changed()) {
            fanController.setFan1Changed(false);
            int newSpeed = constrain(fanController.getSpeed(1) + pageTwoValue, 0, 100);
            fanController.setSpeed(1, newSpeed);
            pageTwoValue = 0;
        }

        // Handle fan 2 adjustment (press 3)
        if (btnConPressCount == 3 && fanController.isFan2Changed()) {
            fanController.setFan2Changed(false);
            int newSpeed = constrain(fanController.getSpeed(2) + pageTwoValue, 0, 100);
            fanController.setSpeed(2, newSpeed);
            pageTwoValue = 0;
        }
    }

    // ===== Page 3: LED Control =====
    else if (currentPage == 3) {
        if (pg3_step == 0) {
            // Step 0: Effect selection
            if (!selectionModeActive) {
                selectionModeActive = true;
                currentIndex = 0;
                listOffset = 0;
            } else {
                // Confirm effect selection
                indx_effect = currentIndex;
                Serial.print("Effect: ");
                Serial.println(colorList[indx_effect]);

                // Move to color selection
                pg3_step = 1;
                currentIndex = 4;
                listOffset = 4;
            }
        }
        else if (pg3_step == 1) {
            // Step 1: Color selection
            if (!selectionModeActive) {
                selectionModeActive = true;
            } else {
                // Confirm color selection
                indx_color = currentIndex;
                Serial.print("Color: ");
                Serial.println(colorList[indx_color]);

                // Apply LED settings
                ledController.setEffectAndColor(indx_effect, indx_color);

                // Reset to effect selection
                pg3_step = 0;
                selectionModeActive = false;
                currentIndex = 0;
                listOffset = 0;
            }
        }
    }
}

/**
 * @brief Handle back button (ROT_BAK) - pause/resume and next track
 */
void handleBackButton() {
    bool isLongPress = false;

    if (!inputHandler.isBackButtonReleased(isLongPress)) return;

    if (isLongPress) {
        // Long press: Play next track
        playNextTrack();
    } else {
        // Short press: Toggle pause/resume
        audioPlayer.togglePause();
    }
}

/**
 * @brief Play next track in playlist
 */
void playNextTrack() {
    audioPlayer.stop();

    if (sdManager.getWavCount() == 0) return;

    // Move to next file
    currentIndex++;
    if (currentIndex >= sdManager.getWavCount()) {
        currentIndex = 0;  // Wrap to first file
    }

    // Play selected file
    String selectedFile = "/" + sdManager.getWavFiles()[currentIndex];
    audioPlayer.play(selectedFile);

    Serial.print("Playing: ");
    Serial.println(selectedFile);
}

/**
 * @brief Save volume to non-volatile storage
 */
void saveVolume() {
    static int lastSaved = -1;

    // Only save if volume changed by at least 2 (reduce wear)
    if (abs(volume - lastSaved) >= 2) {
        prefs.putInt("vol", volume);
        lastSaved = volume;
    }
}
