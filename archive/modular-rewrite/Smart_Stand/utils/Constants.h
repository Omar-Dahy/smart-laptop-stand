#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <FastLED.h>

// ===== Effect Definitions =====
#define EFFECT_STATIC  0
#define EFFECT_RAINBOW 1
#define EFFECT_BLINK   2
#define EFFECT_WIPE    3

// ===== Predefined Colors =====
#define COLOR_RED      CRGB(255,0,0)
#define COLOR_GREEN    CRGB(0,255,0)
#define COLOR_BLUE     CRGB(0,0,255)
#define COLOR_YELLOW   CRGB(255,255,0)
#define COLOR_CYAN     CRGB(0,255,255)
#define COLOR_MAGENTA  CRGB(255,0,255)
#define COLOR_WHITE    CRGB(255,255,255)
#define COLOR_BLACK    CRGB::Black
#define COLOR_ORANGE   CRGB(255,165,0)
#define COLOR_PURPLE   CRGB(128,0,128)
#define COLOR_PINK     CRGB(255,105,180)
#define COLOR_LIME     CRGB(50,205,50)
#define COLOR_TEAL     CRGB(0,128,128)
#define COLOR_GOLD     CRGB(255,215,0)
#define COLOR_NAVY     CRGB(0,0,128)
#define COLOR_CORAL    CRGB(255,127,80)
#define COLOR_GRAY     CRGB(128,128,128)

// ===== Color and Effect Names =====
extern const char* colorList[];
extern const int colorCount;

// ===== Fan Icon Bitmap =====
extern const unsigned char epd_bitmap_fan[];

#endif // CONSTANTS_H
