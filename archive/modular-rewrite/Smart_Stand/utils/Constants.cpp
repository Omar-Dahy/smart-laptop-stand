#include "Constants.h"

// ===== Color and Effect Name List =====
const char* colorList[] = {
    "Solid Color",   // 0
    "Rainbow",       // 1
    "Blink",         // 2
    "Wipe",          // 3
    "Red",           // 4
    "Green",         // 5
    "Blue",          // 6
    "Yellow",        // 7
    "Cyan",          // 8
    "Magenta",       // 9
    "White",         // 10
    "Black",         // 11
    "Orange",        // 12
    "Purple",        // 13
    "Pink",          // 14
    "Lime",          // 15
    "Teal",          // 16
    "Gold",          // 17
    "Navy",          // 18
    "Coral",         // 19
    "Gray",          // 20
    "none",          // 21
    "none",          // 22
    "none",          // 23
    "none"           // 24
};

const int colorCount = sizeof(colorList) / sizeof(colorList[0]);

// ===== Fan Icon Bitmap (20x20 pixels) =====
const unsigned char epd_bitmap_fan[] PROGMEM = {
    0x00, 0x03, 0x00, 0x80, 0x03, 0x00, 0xe0, 0x03, 0x00, 0xe0, 0x03, 0x00, 0xe0, 0x03, 0x00, 0xe0,
    0xf3, 0x03, 0xe0, 0xfb, 0x03, 0xe0, 0xff, 0x07, 0xc0, 0xff, 0x0f, 0x80, 0xff, 0x0f, 0xff, 0x1f,
    0x00, 0xff, 0x3f, 0x00, 0xfe, 0x7f, 0x00, 0xfc, 0x7d, 0x00, 0xfc, 0x7c, 0x00, 0x00, 0x7c, 0x00,
    0x00, 0x7c, 0x00, 0x00, 0x7c, 0x00, 0x00, 0x1c, 0x00, 0x00, 0x0c, 0x00
};
