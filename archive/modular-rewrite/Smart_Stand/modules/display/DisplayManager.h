#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <Arduino.h>
#include <U8g2lib.h>
#include "../../config/pins.h"
#include "../../utils/Constants.h"

/**
 * @brief Manages OLED display rendering for all pages
 */
class DisplayManager {
public:
    /**
     * @brief Constructor
     */
    DisplayManager();

    /**
     * @brief Initialize OLED display
     */
    void begin();

    /**
     * @brief Clear display buffer
     */
    void clear();

    /**
     * @brief Send buffer to display
     */
    void show();

    /**
     * @brief Display SD card file list (Page 1)
     * @param wavFiles Array of WAV filenames
     * @param wavCount Number of files
     * @param currentIndex Selected file index
     * @param listOffset Scroll offset
     * @param volume Current volume level
     * @param temp1 Temperature sensor 1
     * @param temp2 Temperature sensor 2
     * @param selectionActive Selection mode indicator
     */
    void displaySDList(String* wavFiles, int wavCount, int currentIndex,
                       int listOffset, int volume, float temp1, float temp2,
                       bool selectionActive);

    /**
     * @brief Display fan control page (Page 2)
     * @param fan1Speed Fan 1 speed percentage
     * @param fan2Speed Fan 2 speed percentage
     * @param autoMode Automatic mode flag
     * @param buttonPressCount Number of confirm button presses
     */
    void displayPageTwo(int fan1Speed, int fan2Speed, bool autoMode,
                        int buttonPressCount);

    /**
     * @brief Display LED control page (Page 3)
     * @param currentIndex Current selection index
     * @param listOffset Scroll offset for colors
     * @param step Page 3 step (0=effects, 1=colors)
     * @param selectionActive Selection mode indicator
     */
    void displayPageThree(int currentIndex, int listOffset, int step,
                          bool selectionActive);

private:
    U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2;  // OLED display object
    unsigned long lastBlinkTime;               // Last blink toggle time
    bool fanVisible;                           // Fan icon visibility for blink
};

#endif // DISPLAY_MANAGER_H
