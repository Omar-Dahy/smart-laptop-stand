#include <FastLED.h>

// ================= LED CONFIG =================
#define LED_PIN       4
#define NUM_LEDS      43
#define DEFAULT_BRIGHTNESS  40

CRGB leds[NUM_LEDS];

// ================= EFFECT MACROS =================
#define EFFECT_STATIC  0
#define EFFECT_RAINBOW 1
#define EFFECT_BLINK   2
#define EFFECT_WIPE    3

// ================= COLOR MACROS =================
#define COLOR_RED      CRGB(255,0,0)
#define COLOR_GREEN    CRGB(0,255,0)
#define COLOR_BLUE     CRGB(0,0,255)
#define COLOR_YELLOW   CRGB(255,255,0)
#define COLOR_CYAN     CRGB(0,255,255)
#define COLOR_MAGENTA  CRGB(255,0,255)
#define COLOR_WHITE    CRGB(255,255,255)
#define COLOR_BLACK    CRGB::Black

// ================= STATE =================
CRGB currentColor = COLOR_WHITE;
uint8_t currentEffect = EFFECT_STATIC;
uint8_t currentBrightness = DEFAULT_BRIGHTNESS;

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  FastLED.addLeds<WS2812, LED_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(currentBrightness);
  Serial.println("LED Controller Started");
}

// ================= MAIN FUNCTION =================
// Call this in loop()
// color: CRGB value
// effect: macro EFFECT_XXXX
// brightness: 0-255
void updateLEDs(CRGB color = COLOR_WHITE, uint8_t effect = EFFECT_STATIC, uint8_t brightness = DEFAULT_BRIGHTNESS) {
  currentColor = color;
  currentEffect = effect;
  currentBrightness = brightness;
  FastLED.setBrightness(currentBrightness);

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

// ================= EFFECTS =================
void rainbowEffect() {
  static uint8_t hue = 0;
  for(int i = 0; i < NUM_LEDS; i++) {
    leds[i] = CHSV(hue + i*5, 255, 255);
  }
  hue++;
}

void blinkEffect() {
  static bool state = false;
  static unsigned long last = 0;

  if(millis() - last > 500) {
    last = millis();
    state = !state;
    fill_solid(leds, NUM_LEDS, state ? currentColor : COLOR_BLACK);
  }
}

void colorWipe() {
  static int index = 0;
  static unsigned long last = 0;

  if(millis() - last > 30) {
    last = millis();
    leds[index] = currentColor;
    index++;
    if(index >= NUM_LEDS) {
      index = 0;
      fill_solid(leds, NUM_LEDS, COLOR_BLACK);
    }
  }
}

// ================= LOOP =================
void loop() {
  updateLEDs(COLOR_WHITE, EFFECT_RAINBOW, 60);
  delay(20);
}
