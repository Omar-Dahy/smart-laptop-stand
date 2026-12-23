#ifndef LED_CONTROLLER_H
#define LED_CONTROLLER_H

#include <Arduino.h>
#include <FastLED.h>
#include "../../config/config.h"
#include "../../config/pins.h"
#include "../../utils/Constants.h"

/**
 * @brief Controls WS2812 LED strip with various effects
 */
class LEDController {
public:
    /**
     * @brief Constructor
     */
    LEDController();

    /**
     * @brief Initialize LED strip
     */
    void begin();

    /**
     * @brief Update LED strip with color and effect
     * @param color CRGB color value
     * @param effect Effect type (EFFECT_STATIC, EFFECT_RAINBOW, etc.)
     * @param brightness Brightness level (0-255)
     */
    void update(CRGB color = COLOR_WHITE, uint8_t effect = EFFECT_STATIC, uint8_t brightness = DEFAULT_BRIGHTNESS);

    /**
     * @brief Get current color
     * @return Current CRGB color
     */
    CRGB getCurrentColor();

    /**
     * @brief Set effect and color indices
     * @param effectIdx Effect index from colorList
     * @param colorIdx Color index from colorList
     */
    void setEffectAndColor(int effectIdx, int colorIdx);

private:
    CRGB leds[NUM_LEDS];          // LED array
    CRGB currentColor;            // Current selected color
    uint8_t currentEffect;        // Current effect type
    uint8_t currentBrightness;    // Current brightness level

    /**
     * @brief Effect implementations
     */
    void rainbowEffect();
    void blinkEffect();
    void colorWipe();

    /**
     * @brief Convert color index to CRGB color
     * @param colorIdx Index from colorList array
     * @return Corresponding CRGB color
     */
    CRGB indexToColor(int colorIdx);
};

#endif // LED_CONTROLLER_H
