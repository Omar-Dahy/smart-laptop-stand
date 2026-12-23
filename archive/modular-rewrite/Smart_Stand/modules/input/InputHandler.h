#ifndef INPUT_HANDLER_H
#define INPUT_HANDLER_H

#include <Arduino.h>
#include "../../config/pins.h"

/**
 * @brief Handles rotary encoder and button inputs
 */
class InputHandler {
public:
    /**
     * @brief Constructor
     */
    InputHandler();

    /**
     * @brief Initialize input pins and interrupts
     */
    void begin();

    /**
     * @brief Process encoder rotation (call in loop)
     * @return Encoder direction: +1 CW, -1 CCW, 0 no change
     */
    int8_t processEncoder();

    /**
     * @brief Check if page button was pressed
     * @return true if pressed this cycle
     */
    bool isPageButtonPressed();

    /**
     * @brief Check if confirm button was pressed
     * @return true if pressed this cycle
     */
    bool isConfirmButtonPressed();

    /**
     * @brief Check back button state (short/long press)
     * @param isLongPress Reference to store long press detection
     * @return true if button was released this cycle
     */
    bool isBackButtonReleased(bool &isLongPress);

    /**
     * @brief Reset encoder direction
     */
    void resetEncoder();

    /**
     * @brief Interrupt service routine for encoder
     */
    static void IRAM_ATTR readEncoderISR();

private:
    static volatile int8_t encoderDir;     // Encoder direction: +1, -1, or 0
    static volatile int lastRotA;          // Last state of ROT_A
    static volatile int lastRotB;          // Last state of ROT_B

    int lastPageButtonState;               // Previous ROT_BTN state
    int lastConfirmButtonState;            // Previous ROT_CON state
    int lastBackButtonState;               // Previous ROT_BAK state
    unsigned long backButtonPressTime;     // Time when back button was pressed
};

#endif // INPUT_HANDLER_H
