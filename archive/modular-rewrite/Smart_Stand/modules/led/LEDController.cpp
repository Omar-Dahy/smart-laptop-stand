#include "LEDController.h"

LEDController::LEDController()
    : currentColor(COLOR_WHITE), currentEffect(EFFECT_STATIC),
      currentBrightness(DEFAULT_BRIGHTNESS) {}

void LEDController::begin() {
    // Initialize FastLED library
    FastLED.addLeds<WS2812, LED_PIN, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(currentBrightness);
}

void LEDController::update(CRGB color, uint8_t effect, uint8_t brightness) {
    currentColor = color;
    currentEffect = effect;
    currentBrightness = brightness;
    FastLED.setBrightness(currentBrightness);

    // Execute selected effect
    switch(currentEffect) {
        case EFFECT_STATIC:
            fill_solid(leds, NUM_LEDS, currentColor);
            break;

        case EFFECT_RAINBOW:
            rainbowEffect();
            break;

        case EFFECT_BLINK:
            blinkEffect();
            break;

        case EFFECT_WIPE:
            colorWipe();
            break;
    }

    FastLED.show();
}

void LEDController::rainbowEffect() {
    static uint8_t hue = 0;

    // Create rainbow by offsetting hue for each LED
    for(int i = 0; i < NUM_LEDS; i++) {
        leds[i] = CHSV(hue + i*5, 255, 255);
    }

    hue++;  // Animate rainbow
}

void LEDController::blinkEffect() {
    static bool state = false;
    static unsigned long last = 0;

    // Toggle every 500ms
    if(millis() - last > 500) {
        last = millis();
        state = !state;
        fill_solid(leds, NUM_LEDS, state ? currentColor : COLOR_BLACK);
    }
}

void LEDController::colorWipe() {
    static int index = 0;
    static unsigned long last = 0;

    // Light up one LED at a time
    if(millis() - last > 30) {
        last = millis();
        leds[index] = currentColor;
        index++;

        // Reset when complete
        if(index >= NUM_LEDS) {
            index = 0;
            fill_solid(leds, NUM_LEDS, COLOR_BLACK);
        }
    }
}

CRGB LEDController::getCurrentColor() {
    return currentColor;
}

void LEDController::setEffectAndColor(int effectIdx, int colorIdx) {
    CRGB color = indexToColor(colorIdx);
    update(color, effectIdx, currentBrightness);
}

CRGB LEDController::indexToColor(int colorIdx) {
    // Map color list index to CRGB color
    switch (colorIdx) {
        case 4: return COLOR_RED;
        case 5: return COLOR_GREEN;
        case 6: return COLOR_BLUE;
        case 7: return COLOR_YELLOW;
        case 8: return COLOR_CYAN;
        case 9: return COLOR_MAGENTA;
        case 10: return COLOR_WHITE;
        case 11: return COLOR_BLACK;
        case 12: return COLOR_ORANGE;
        case 13: return COLOR_PURPLE;
        case 14: return COLOR_PINK;
        case 15: return COLOR_LIME;
        case 16: return COLOR_TEAL;
        case 17: return COLOR_GOLD;
        case 18: return COLOR_NAVY;
        case 19: return COLOR_CORAL;
        case 20: return COLOR_GRAY;
        default: return COLOR_WHITE;
    }
}
