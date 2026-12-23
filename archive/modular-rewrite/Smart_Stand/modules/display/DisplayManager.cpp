#include "DisplayManager.h"

DisplayManager::DisplayManager()
    : u8g2(U8G2_R0, U8X8_PIN_NONE, OLED_SCL, OLED_SDA),
      lastBlinkTime(0), fanVisible(true) {}

void DisplayManager::begin() {
    u8g2.begin();
}

void DisplayManager::clear() {
    u8g2.clearBuffer();
}

void DisplayManager::show() {
    u8g2.sendBuffer();
}

void DisplayManager::displaySDList(String* wavFiles, int wavCount, int currentIndex,
                                   int listOffset, int volume, float temp1, float temp2,
                                   bool selectionActive) {
    u8g2.setFont(u8g2_font_ncenB08_tr);

    // Display volume
    u8g2.setCursor(0, 12);
    u8g2.print("Vol:");
    u8g2.print(volume);

    // Display temperatures
    u8g2.setCursor(40, 12);
    u8g2.print("|temp:");
    u8g2.print((int)temp1);
    u8g2.print("|");
    u8g2.print((int)temp2);

    // Separator line
    u8g2.drawLine(0, 18, 128, 18);

    // Display file list (5 items visible)
    for (int i = 0; i < 5; i++) {
        int fileIndex = listOffset + i;
        if (fileIndex >= wavCount) break;

        u8g2.setCursor(0, 30 + i * 10);

        // Highlight selected item
        if (fileIndex == currentIndex) {
            u8g2.print("> ");
        } else {
            u8g2.print("  ");
        }

        u8g2.print(wavFiles[fileIndex]);
    }

    // Scroll indicators
    if (listOffset > 0) u8g2.drawStr(110, 22, "^");
    if (listOffset + 5 < wavCount) u8g2.drawStr(110, 60, "v");

    // Selection mode indicator
    if (selectionActive) u8g2.drawStr(105, 10, "SEL");
}

void DisplayManager::displayPageTwo(int fan1Speed, int fan2Speed, bool autoMode,
                                    int buttonPressCount) {
    u8g2.setFont(u8g2_font_ncenB08_tr);

    // Display auto mode status
    u8g2.setCursor(92, 12);
    u8g2.print(autoMode ? "ON " : "OFF");

    // Handle different button press states
    if (buttonPressCount == 0) {
        // Initial state: show both fans
        u8g2.setCursor(12, 12);
        u8g2.print("AUTOMATIC:");
        u8g2.drawXBMP(76, 30, 20, 20, epd_bitmap_fan);
        u8g2.drawXBMP(28, 30, 20, 20, epd_bitmap_fan);
    }
    else if (buttonPressCount == 1) {
        // Auto mode selection: blink "AUTOMATIC" text
        u8g2.drawXBMP(76, 30, 20, 20, epd_bitmap_fan);
        u8g2.drawXBMP(28, 30, 20, 20, epd_bitmap_fan);

        if (millis() - lastBlinkTime >= BLINK_INTERVAL) {
            lastBlinkTime = millis();
            fanVisible = !fanVisible;
        }

        if (fanVisible) {
            u8g2.setCursor(12, 12);
            u8g2.print("AUTOMATIC:");
        }
    }
    else if (buttonPressCount == 2) {
        // Fan 1 control: blink fan 1 icon
        u8g2.setCursor(12, 12);
        u8g2.print("AUTOMATIC:");
        u8g2.drawXBMP(76, 30, 20, 20, epd_bitmap_fan);

        if (millis() - lastBlinkTime >= BLINK_INTERVAL) {
            lastBlinkTime = millis();
            fanVisible = !fanVisible;
        }

        if (fanVisible) {
            u8g2.drawXBMP(28, 30, 20, 20, epd_bitmap_fan);
        }
    }
    else if (buttonPressCount == 3) {
        // Fan 2 control: blink fan 2 icon
        u8g2.setCursor(12, 12);
        u8g2.print("AUTOMATIC:");
        u8g2.drawXBMP(28, 30, 20, 20, epd_bitmap_fan);

        if (millis() - lastBlinkTime >= BLINK_INTERVAL) {
            lastBlinkTime = millis();
            fanVisible = !fanVisible;
        }

        if (fanVisible) {
            u8g2.drawXBMP(76, 30, 20, 20, epd_bitmap_fan);
        }
    }

    // Display fan speeds
    u8g2.setCursor(28, 60);
    u8g2.print(fan1Speed);
    u8g2.setCursor(76, 60);
    u8g2.print(fan2Speed);
}

void DisplayManager::displayPageThree(int currentIndex, int listOffset, int step,
                                      bool selectionActive) {
    u8g2.setFont(u8g2_font_ncenB08_tr);

    u8g2.setCursor(0, 12);
    u8g2.drawLine(0, 18, 128, 18);

    if (step == 0) {
        // Step 0: Effect selection (first 4 items)
        u8g2.print("Effects:");

        for (int i = 0; i < 4; i++) {
            u8g2.setCursor(0, 30 + i * 10);

            if (i == currentIndex) {
                u8g2.print("> ");
            } else {
                u8g2.print("  ");
            }

            u8g2.print(colorList[i]);
        }
    }
    else if (step == 1) {
        // Step 1: Color selection (items 4 onwards)
        u8g2.print("Colors:");

        for (int i = 0; i < 5; i++) {
            int index = listOffset + i;
            if (index >= colorCount) break;

            u8g2.setCursor(0, 30 + i * 10);

            if (index == currentIndex) {
                u8g2.print("> ");
            } else {
                u8g2.print("  ");
            }

            u8g2.print(colorList[index]);
        }

        // Scroll indicators
        if (listOffset > 4) u8g2.drawStr(110, 22, "^");
        if (listOffset + 5 < colorCount) u8g2.drawStr(110, 60, "v");
    }

    // Selection mode indicators
    if (selectionActive) {
        if (step == 0) {
            u8g2.drawStr(60, 10, "SEL EFF");
        } else {
            u8g2.drawStr(60, 10, "SEL COLOR");
        }
    }
}
