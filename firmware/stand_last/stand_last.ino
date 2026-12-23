// Repository preparation: use a private local header or the placeholder example.
#if __has_include("config.local.h")
#include "config.local.h"
#else
#include "config.example.h"
#endif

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

int lastBakState = HIGH;
int bakPressCount = 0; // عدد الضغطات المتتالية السريعة
unsigned long lastBakPress = 0;

int pg3_step = 0;
// ===== Color List =====
const char* colorList[] = {
	"Solid Color",
	"Rainbow",
	"Blink",
	"Wipe",
	"Red",
	"Green",
	"Blue",
	"Yellow",
	"Cyan",
	"Magenta",
	"White",
	"Black",
	"Orange",
	"Purple",
	"Pink",
	"Lime",
	"Teal",
	"Gold",
	"Navy",
	"Coral",
	"Gray",
  "none",
  "none",
  "none",
  "none"
};
const int colorCount = sizeof(colorList) / sizeof(colorList[0]);
// ================= LED CONFIG =================
#define LED_PIN       4
#define NUM_LEDS      70
#define DEFAULT_BRIGHTNESS  40
CRGB leds[NUM_LEDS];
int numofSEL_pg3 = 0;
int indx_effect = 0;
int indx_color = 0;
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
#define COLOR_ORANGE   CRGB(255,165,0)
#define COLOR_PURPLE   CRGB(128,0,128)
#define COLOR_PINK     CRGB(255,105,180)
#define COLOR_LIME     CRGB(50,205,50)
#define COLOR_TEAL     CRGB(0,128,128)
#define COLOR_GOLD     CRGB(255,215,0)
#define COLOR_NAVY     CRGB(0,0,128)
#define COLOR_CORAL    CRGB(255,127,80)
#define COLOR_GRAY     CRGB(128,128,128)

// ================= STATE =================
CRGB currentColor = COLOR_WHITE;
uint8_t currentEffect = EFFECT_STATIC;
uint8_t currentBrightness = DEFAULT_BRIGHTNESS;


#define ONE_WIRE_BUS 16

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

float temp1 = 20;
float temp2 = 20;

Preferences prefs;

// Fan settings
const int freq = 25000;   // 25 kHz
const int resolution = 8; // 8-bit PWM
// Fan pins
const int fanPins[] = {13, 14}; // Fan1, Fan2
CRGB colornow = COLOR_RED;
// 'fan', 20x20px
const unsigned char epd_bitmap_fan [] PROGMEM = {
	0x00, 0x03, 0x00, 0x80, 0x03, 0x00, 0xe0, 0x03, 0x00, 0xe0, 0x03, 0x00, 0xe0, 0x03, 0x00, 0xe0,
	0xf3, 0x03, 0xe0, 0xfb, 0x03, 0xe0, 0xff, 0x07, 0xc0, 0xff, 0x0f, 0x80, 0xff, 0x0f, 0xff, 0x1f,
	0x00, 0xff, 0x3f, 0x00, 0xfe, 0x7f, 0x00, 0xfc, 0x7d, 0x00, 0xfc, 0x7c, 0x00, 0x00, 0x7c, 0x00,
	0x00, 0x7c, 0x00, 0x00, 0x7c, 0x00, 0x00, 0x1c, 0x00, 0x00, 0x0c, 0x00
};
int fan1 = 50, fan2 = 0;
int fan1flag = 0, fan2flag = 0; // 0 > not changed, 1 > changed
int autoflag = 0; // 0 > off, 1 > on
int lastpageTwoValue = 0;
// ===== Global variable =====
int btnConPressCount = 0;       // counts ROT_CON presses
int lastBtnConStatePage2 = HIGH; // previous ROT_CON state for page 2
#define LOOP_THRESHOLD 0
unsigned long lastBlinkTime = 0;
bool fanVisible = true;
const unsigned long blinkInterval = 200; // ms
// ===== GPIOs =====
#define SD_CS 5
#define SD_MOSI 23
#define SD_MISO 19
#define SD_SCK 18

#define I2S_DOUT 22
#define I2S_BCLK 26
#define I2S_LRC 25
#define I2S_PORT I2S_NUM_0

#define OLED_SDA 21
#define OLED_SCL 17

#define ROT_A 32
#define ROT_B 33
#define ROT_BTN 27
#define ROT_CON 35
#define ROT_BAK 34
// ===== Web =====
WebServer server(80);
const char* ssid = STAND_AP_SSID;
const char* password = STAND_AP_PASSWORD;

// ===== Audio =====
File audioFile;
File uploadFile;
String selectedFile = "";

// ===== UI Mode =====
enum UIMode { MODE_VOLUME, MODE_SELECT };
volatile UIMode uiMode = MODE_VOLUME;

// ===== OLED =====
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, OLED_SCL, OLED_SDA);

// ===== Encoder direction flags =====
volatile int8_t encoderDir = 0;  // +1 for CW, -1 for CCW
volatile int lastRotA = HIGH;
volatile int lastRotB = HIGH;

// ===== Page Control =====
int currentPage = 1;        // default page = SD card list
int lastButtonState = HIGH;      // ROT_BTN previous state
int lastConfirmState = HIGH;     // ROT_CON previous state
int currentIndex = 0;            // Selected file index
int listOffset = 0;              // SD list scroll offset
bool isPlaying = false;
bool isPaused = true;
int volume = 50;                 // Example volume
int pageTwoValue = 50;                 // Example volume
int playCount = 0;
bool selectionModeActive = false;  // true when choosing a file
// ===== Files =====
#define MAX_FILES 50
String wavFiles[MAX_FILES];
int wavCount = 0;

struct Timer {
    unsigned long last;
    unsigned long interval;
};

Timer temp_Timer = {0, 1000};     // 50 ms refresh

bool isReady(Timer &t) {
    unsigned long now = millis();
    if (now - t.last >= t.interval) {
        t.last = now;
        return true;
    }
    return false;
}

void setFanSpeed(int fanNumber, int speedPercent) {
  // Sanity check
  if(fanNumber < 1 || fanNumber > 2) return;
  if(speedPercent < 0) speedPercent = 0;
  if(speedPercent > 100) speedPercent = 100;

  int dutyRaw = map(speedPercent, 0, 100, 0, 255);
  ledcAttach(fanPins[fanNumber - 1], freq, resolution);
  ledcWrite(fanPins[fanNumber - 1], dutyRaw);

}
// ===== SD =====
bool checkSD() {
    if (!SD.begin(SD_CS, SPI, 12000000)) {
        Serial.println("SD not ready!");
        return false;
    }
    return true;
}

// ===== WAV Setup =====
bool setupWav(File &file) {
    if (!file) return false;

    uint16_t channels;
    uint32_t sampleRate;
    uint16_t bitsPerSample;

    file.seek(22); file.read((uint8_t*)&channels, 2);
    file.seek(24); file.read((uint8_t*)&sampleRate, 4);
    file.seek(34); file.read((uint8_t*)&bitsPerSample, 2);

    if (bitsPerSample != 16 || channels != 1) {
        Serial.println("Unsupported WAV: must be 16-bit mono");
        return false;
    }

    i2s_set_clk(I2S_PORT, sampleRate, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_MONO);
    file.seek(44);
    return true;
}

// ===== Scan SD =====
void scanSD() {
    wavCount = 0;
    if (!checkSD()) return;

    File root = SD.open("/");
    File file = root.openNextFile();

    while (file && wavCount < MAX_FILES) {
        String name = file.name();
        if (name.endsWith(".wav")) {
            if (name.startsWith("/")) name = name.substring(1);
            wavFiles[wavCount++] = name;
        }
        file = root.openNextFile();
    }

    encoderDir = 0;
    currentIndex = 0;
    listOffset = 0;
}

// ===== Encoder ISR =====
void IRAM_ATTR readEncoder() {
    int rotA = digitalRead(ROT_A);
    int rotB = digitalRead(ROT_B);

    if (rotA != lastRotA) {
        encoderDir = (rotA == rotB) ? 1 : -1;
    }

    lastRotA = rotA;
    lastRotB = rotB;
}

void processEncoder() {
    if (encoderDir != 0) {
        int dir = encoderDir;
        encoderDir = 0;  // reset immediately

        if (currentPage == 2) {              // Page Two rotary
            fan1flag = 1;
            fan2flag = 1;
            pageTwoValue += dir;
            pageTwoValue = constrain(pageTwoValue, -100, 100);
        }
        else if (currentPage == 3) {    // volume control
          if (pg3_step == 0) {
              currentIndex += dir;
              currentIndex = constrain(currentIndex, 0, 3); // أول 4 فقط
          }
          else if (pg3_step == 1) {
              currentIndex += dir;
              currentIndex = constrain(currentIndex, 4, colorCount - 1);
              if (currentIndex >= listOffset + 5) listOffset = currentIndex - 4;
              if (currentIndex < listOffset) listOffset = currentIndex;
          }
        //////////////////////////////////////////
        }
        else if (!selectionModeActive) {
            volume += dir * 2;
            volume = constrain(volume, 0, 100);
        }
        else {                              // SD list selection
            currentIndex += dir;
            currentIndex = constrain(currentIndex, 0, wavCount - 1);

            if (currentIndex >= listOffset + 5) listOffset = currentIndex - 4;
            if (currentIndex < listOffset) listOffset = currentIndex;
        }
    }
}

// ===== Web =====
String getFileListHTML() {
    String html = "<ul>";
    for (int i = 0; i < wavCount; i++) {
        html += "<li>" + wavFiles[i] + " <a href='/play?file=" + wavFiles[i] + "'>Play</a></li>";
    }
    html += "</ul>";
    return html;
}

void handleRoot() {
    String html = "<html><body>";
    html += "<h2>ESP32 Audio Player</h2>";
    html += "<form method='POST' action='/upload' enctype='multipart/form-data'>";
    html += "<input type='file' name='audio'><input type='submit'></form>";
    html += "<br><a href='/pause'><button>Pause/Resume</button></a>";
    html += "<a href='/stop'><button>Stop</button></a>";
    html += "<p>Play Count: " + String(playCount) + "</p>";
    html += getFileListHTML();
    html += "</body></html>";
    server.send(200, "text/html", html);
}

void handleUpload() {
    HTTPUpload& upload = server.upload();

    if (upload.status == UPLOAD_FILE_START) {
        String filename = "/" + upload.filename;
        SD.remove(filename);
        uploadFile = SD.open(filename, FILE_WRITE);

    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (uploadFile) uploadFile.write(upload.buf, upload.currentSize);

    } else if (upload.status == UPLOAD_FILE_END) {
        if (uploadFile) uploadFile.close();
        scanSD();
        handleRoot();
    }
}

void handlePlay() {
    if (server.hasArg("file")) {
        selectedFile = "/" + server.arg("file");

        if (!checkSD()) return;
        if (audioFile) audioFile.close();

        audioFile = SD.open(selectedFile);

        if (audioFile && setupWav(audioFile)) {
            i2s_start(I2S_PORT);
            isPlaying = true;
            isPaused = false;
            playCount = 0;
        }
    }
    handleRoot();
}

void handlePause() {
    if (isPlaying) isPaused = !isPaused;
    handleRoot();
}

void handleStop() {
    stopAudio();
    handleRoot();
}

//===== Audio Playback Function =====
void handleAudioPlayback() {
    if (isPlaying && !isPaused && audioFile) {
        static uint8_t buffer[4096];
        size_t bytesRead = audioFile.read(buffer, sizeof(buffer));

        if (bytesRead == 0) {
            audioFile.close();
            i2s_stop(I2S_PORT);
            i2s_zero_dma_buffer(I2S_PORT);
            isPlaying = false;
            isPaused = true;
            return;
        }

        int16_t* samples = (int16_t*)buffer;
        int sampleCount = bytesRead / 2;
        for (int i = 0; i < sampleCount; i++) samples[i] = (samples[i] * volume) / 100;

        size_t written;
        i2s_write(I2S_PORT, buffer, bytesRead, &written, portMAX_DELAY);

      if (audioFile.available() <= LOOP_THRESHOLD) {
        stopAudio();
        // ابدأ تاني
        audioFile = SD.open(selectedFile);
        if (audioFile && setupWav(audioFile)) {
            i2s_start(I2S_PORT);
            isPlaying = true;
            isPaused = false;
            playCount++;
        }
      }
    }
}
void stopAudio() {
    if (audioFile) audioFile.close();
    i2s_stop(I2S_PORT);
    i2s_zero_dma_buffer(I2S_PORT);  // ← امسح الـ buffer
    i2s_start(I2S_PORT);            // ← ابدأه تاني عشان يكون جاهز
    isPlaying = false;
    isPaused = true;
}
/*
void handleAudioPlayback() {
    if (isPlaying && !isPaused && audioFile) {
        static uint8_t buffer[4096];
        size_t bytesRead = audioFile.read(buffer, sizeof(buffer));

        if (bytesRead == 0) {
            // خلصت → ارجع للأول
            audioFile.seek(44);
            playCount++;
            return;
        }

        int16_t* samples = (int16_t*)buffer;
        int sampleCount = bytesRead / 2;
        for (int i = 0; i < sampleCount; i++) samples[i] = (samples[i] * volume) / 100;

        size_t written;
        i2s_write(I2S_PORT, buffer, bytesRead, &written, portMAX_DELAY);
    }
}
*/

void saveVolume() {
    static int lastSaved = -1;

    if (abs(volume - lastSaved) >= 2) { // avoid excessive writes
        prefs.putInt("vol", volume);
        lastSaved = volume;
    }
}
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

// ===== Setup =====
void setup() {
    Serial.begin(115200);

    FastLED.addLeds<WS2812, LED_PIN, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(currentBrightness);

    prefs.begin("audio", false);
    volume = prefs.getInt("vol", 50); // default = 50
    volume = constrain(volume, 0, 100);

    SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);

    int attempts = 0;
    while (!SD.begin(SD_CS, SPI, 12000000) && attempts < 3) {
        delay(500);
        attempts++;
    }

    if (attempts >= 3) while (1);

    pinMode(SD_CS, OUTPUT);
    digitalWrite(SD_CS, HIGH);

    scanSD();

    WiFi.softAP(ssid, password);

    server.on("/", handleRoot);
    server.on("/upload", HTTP_POST, [](){}, handleUpload);
    server.on("/play", handlePlay);
    server.on("/pause", handlePause);
    server.on("/stop", handleStop);
    server.begin();

    // ===== I2S =====
    i2s_config_t config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = 22050,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_I2S,
        .intr_alloc_flags = 0,
        .dma_buf_count = 16,
        .dma_buf_len = 1024
    };

    i2s_pin_config_t pins = {
        .bck_io_num = I2S_BCLK,
        .ws_io_num = I2S_LRC,
        .data_out_num = I2S_DOUT,
        .data_in_num = I2S_PIN_NO_CHANGE
    };

    i2s_driver_install(I2S_PORT, &config, 0, NULL);
    i2s_set_pin(I2S_PORT, &pins);

    u8g2.begin();

    pinMode(ROT_A, INPUT_PULLUP);
    pinMode(ROT_B, INPUT_PULLUP);
    pinMode(ROT_BTN, INPUT_PULLUP);
    pinMode(ROT_CON, INPUT);
    pinMode(ROT_BAK, INPUT);

    attachInterrupt(digitalPinToInterrupt(ROT_A), readEncoder, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ROT_B), readEncoder, CHANGE);

    setFanSpeed(1, fan1);
    setFanSpeed(2, fan2);

    sensors.begin();
}

void test_TEMP(){
  sensors.requestTemperatures();

  temp1 = sensors.getTempCByIndex(0);
  temp2 = sensors.getTempCByIndex(1);

  if (temp1 == DEVICE_DISCONNECTED_C) {
    temp1 = DEVICE_DISCONNECTED_C;
  }
  if (temp2 == DEVICE_DISCONNECTED_C) {
    temp2 = DEVICE_DISCONNECTED_C;
  }
}

// Convert temperature to fan speed (0–100 %)
uint8_t getFanSpeed(float temp) {
    if (temp < 35.0) {
        return 0;    // OFF
    }
    else if (temp < 45.0) {
        return 30;   // 30%
    }
    else if (temp < 55.0) {
        return 60;   // 60%
    }
    else if (temp < 65.0) {
        return 100;  // 100%
    }
    else {
        return 100;  // Max
    }
}

// Apply control for both fans
void updateFans(float temp1, float temp2) {
    uint8_t fan1Speed = getFanSpeed(temp1);
    uint8_t fan2Speed = getFanSpeed(temp2);

    setFanSpeed(1, fan1Speed);
    setFanSpeed(2, fan2Speed);
}

void playNextTrack() {
    stopAudio();
    if (wavCount == 0) return;

    // روح للأغنية الجاية
    currentIndex++;
    if (currentIndex >= wavCount) currentIndex = 0;

    selectedFile = "/" + wavFiles[currentIndex];
    if (!checkSD()) return;
    if (audioFile) audioFile.close();

    audioFile = SD.open(selectedFile);
    if (audioFile && setupWav(audioFile)) {
        i2s_start(I2S_PORT);
        isPlaying = true;
        isPaused = false;
        playCount = 0;
        Serial.print("Playing: "); Serial.println(selectedFile);
    }
}

void handleBakButton() {
    int bak = digitalRead(ROT_BAK);
    unsigned long now = millis();

    // لما يضغط سجل الوقت
    if (bak == LOW && lastBakState == HIGH) {
        lastBakPress = now;
    }

    // لما يرفع اصبعه
    if (bak == HIGH && lastBakState == LOW) {
        unsigned long holdTime = now - lastBakPress;

        if (holdTime >= 800) {
            // ضغطة طويلة → الأغنية الجاية
            playNextTrack();
        } else {
            // ضغطة قصيرة → pause/resume
            if (isPlaying) {
                isPaused = !isPaused;
                if (isPaused) {
                    i2s_stop(I2S_PORT);
                    i2s_zero_dma_buffer(I2S_PORT);
                } else {
                    i2s_start(I2S_PORT);
                }
            }
        }
        delay(150);
    }

    lastBakState = bak;
}

void handleConfirmButton() {
    int btn_con = digitalRead(ROT_CON);

    if (btn_con == LOW && lastConfirmState == HIGH) {

        // ===== Page 1 =====
        if (currentPage == 1 && wavCount > 0) {
            if (!selectionModeActive) {
                selectionModeActive = true;
            } else {
                selectedFile = "/" + wavFiles[currentIndex];
                if (!checkSD()) { lastConfirmState = btn_con; return; }
                if (audioFile) audioFile.close();
                audioFile = SD.open(selectedFile);
                if (audioFile && setupWav(audioFile)) {
                    i2s_start(I2S_PORT);
                    isPlaying = true;
                    isPaused = false;
                    playCount = 0;
                }
                selectionModeActive = false;
            }
        }

        // ===== Page 2 =====
        else if (currentPage == 2) {
            btnConPressCount++;
            if (btnConPressCount >= 4) {
                btnConPressCount = 0;
                pageTwoValue = 0;
                lastpageTwoValue = 0;
            }
            fan1flag = 1;
            fan2flag = 1;
        }

        // ===== Page 3 =====
        else if (currentPage == 3) {
            if (pg3_step == 0) {
                if (!selectionModeActive) {
                    selectionModeActive = true;
                    currentIndex = 0;
                    listOffset = 0;
                } else {
                    indx_effect = currentIndex;
                    Serial.print("Effect: "); Serial.println(colorList[indx_effect]);
                    pg3_step = 1;
                    currentIndex = 4;
                    listOffset = 4;
                }
            }
            else if (pg3_step == 1) {
                if (!selectionModeActive) {
                    selectionModeActive = true;
                } else {
                    indx_color = currentIndex;
                    Serial.print("Color: "); Serial.println(colorList[indx_color]);
                    colorledstrip();
                    pg3_step = 0;
                    selectionModeActive = false;
                    currentIndex = 0;
                    listOffset = 0;
                }
            }
        }

        delay(150); // debounce
    }

    lastConfirmState = btn_con;
}

// ===== OLED Screen Functions =====
void displaySDList() {
    btnConPressCount = 0;
    pageTwoValue = 0;
    lastpageTwoValue = 0;

    u8g2.setCursor(0, 12); u8g2.print("Vol:"); u8g2.print(volume);
    u8g2.drawLine(0, 18, 128, 18);

    for (int i = 0; i < 5; i++) {
        int fileIndex = listOffset + i;
        if (fileIndex >= wavCount) break;

        u8g2.setCursor(0, 30 + i * 10);
        if (fileIndex == currentIndex) u8g2.print("> ");
        else u8g2.print("  ");
        u8g2.print(wavFiles[fileIndex]);
    }

    if (listOffset > 0) u8g2.drawStr(110, 22, "^");
    if (listOffset + 5 < wavCount) u8g2.drawStr(110, 60, "v");
}

void displayPageTwo() {
    u8g2.setCursor(92, 12);
    u8g2.print(autoflag == 0 ? "OFF" : "ON ");

    if (btnConPressCount == 0) {
        u8g2.setCursor(12, 12); u8g2.print("AUTOMATIC:");
        u8g2.drawXBMP(76, 30, 20, 20, epd_bitmap_fan);
        u8g2.drawXBMP(28, 30, 20, 20, epd_bitmap_fan);
    }
    else if (btnConPressCount == 1) {
        u8g2.drawXBMP(76, 30, 20, 20, epd_bitmap_fan);
        u8g2.drawXBMP(28, 30, 20, 20, epd_bitmap_fan);
        if (millis() - lastBlinkTime >= blinkInterval) {
            lastBlinkTime = millis();
            fanVisible = !fanVisible;
        }
        if (fanVisible) { u8g2.setCursor(12, 12); u8g2.print("AUTOMATIC:"); }

        if (lastpageTwoValue > pageTwoValue) { autoflag = 1; lastpageTwoValue = pageTwoValue; }
        else if (lastpageTwoValue < pageTwoValue) { autoflag = 0; lastpageTwoValue = pageTwoValue; }
        pageTwoValue = 0;
    }

    if (autoflag == 1) {
        updateFans(temp1, temp2);
        btnConPressCount = 0;
    } else {
        if (btnConPressCount == 2) {
            u8g2.setCursor(12, 12); u8g2.print("AUTOMATIC:");
            u8g2.drawXBMP(76, 30, 20, 20, epd_bitmap_fan);
            if (millis() - lastBlinkTime >= blinkInterval) { lastBlinkTime = millis(); fanVisible = !fanVisible; }
            if (fanVisible) u8g2.drawXBMP(28, 30, 20, 20, epd_bitmap_fan);
            if (fan1flag == 1) {
                fan1flag = 0;
                fan1 = constrain(fan1 + pageTwoValue, 0, 100);
                pageTwoValue = 0;
            }
        }
        else if (btnConPressCount == 3) {
            u8g2.setCursor(12, 12); u8g2.print("AUTOMATIC:");
            u8g2.drawXBMP(28, 30, 20, 20, epd_bitmap_fan);
            if (millis() - lastBlinkTime >= blinkInterval) { lastBlinkTime = millis(); fanVisible = !fanVisible; }
            if (fanVisible) u8g2.drawXBMP(76, 30, 20, 20, epd_bitmap_fan);
            if (fan2flag == 1) {
                fan2flag = 0;
                fan2 = constrain(fan2 + pageTwoValue, 0, 100);
                pageTwoValue = 0;
            }
        }
    }

    u8g2.setCursor(28, 60); u8g2.print(fan1);
    u8g2.setCursor(76, 60); u8g2.print(fan2);
    setFanSpeed(1, fan1);
    setFanSpeed(2, fan2);
}

// ===== OLED Display Function for Page 3 =====
// في displayPageThree
void displayPageThree() {
    u8g2.setCursor(0, 12);
    u8g2.drawLine(0, 18, 128, 18);

    if (pg3_step == 0) {
        u8g2.print("Effects:");
        for (int i = 0; i < 4; i++) {  // أول 4 فقط
            u8g2.setCursor(0, 30 + i * 10);
            if (i == currentIndex) u8g2.print("> ");
            else u8g2.print("  ");
            u8g2.print(colorList[i]);
        }
    }
    else if (pg3_step == 1) {
        u8g2.print("Colors:");
        for (int i = 0; i < 5; i++) {
            int index = listOffset + i;
            if (index >= colorCount) break;

            u8g2.setCursor(0, 30 + i * 10);
            if (index == currentIndex) u8g2.print("> ");
            else u8g2.print("  ");
            u8g2.print(colorList[index]);
        }
        if (listOffset > 4) u8g2.drawStr(110, 22, "^");
        if (listOffset + 5 < colorCount) u8g2.drawStr(110, 60, "v");
    }
}

// ===== Modify loop() =====
int numberofpressCON = 0;
int test_flag = 0;
void loop() {
    server.handleClient(); // if using WiFi server
    // ----- Process rotary -----
    processEncoder();
    handleBakButton();
    handleAudioPlayback();
    handleConfirmButton();
    handleAudioPlayback();

    // ----- Page switching with ROT_BTN -----
    int btn = digitalRead(ROT_BTN);
    if (btn == LOW && lastButtonState == HIGH) {
        currentPage++;
        if (currentPage > 3) currentPage = 1; // 1 = SD list default
        selectionModeActive = false; // reset selection on page change
        delay(150); // simple debounce
    }
    lastButtonState = btn;


    // ----- OLED Display -----
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB08_tr);

    switch (currentPage) {
        case 1:
            displaySDList();
            if (selectionModeActive) u8g2.drawStr(105, 10, "SEL"); // show selection
            u8g2.setCursor(40, 12);
            u8g2.print("|temp:");
            u8g2.print((int)temp1);
            u8g2.print("|");
            u8g2.print((int)temp2);
        break;
        case 2:
            displayPageTwo();
        break;
        case 3:
          displayPageThree();
          if (selectionModeActive) {
            if (pg3_step == 0) u8g2.drawStr(60, 10, "SEL EFF");
            else u8g2.drawStr(60, 10, "SEL COLOR");
          }
        break;
    }
    if(isReady(temp_Timer)){
      test_TEMP();
    }
    if(autoflag == 1){//automatic ON
      updateFans(temp1,temp1);
    }
    if(indx_effect == 1){
      updateLEDs(COLOR_WHITE ,EFFECT_RAINBOW, DEFAULT_BRIGHTNESS);
    }
    else if(indx_effect == 2){
      updateLEDs(colornow ,EFFECT_BLINK, DEFAULT_BRIGHTNESS);
    }
    else if(indx_effect == 3){
      updateLEDs(colornow ,EFFECT_WIPE, DEFAULT_BRIGHTNESS);
    }
    u8g2.sendBuffer();
}

void colorledstrip(){
  //indx_color   4

    switch (indx_color){
    case 4:
      colornow = COLOR_RED;
    break;
    case 5:
      colornow = COLOR_GREEN;
    break;
    case 6:
      colornow = COLOR_BLUE;
    break;
    case 7:
      colornow = COLOR_YELLOW;
    break;
	  case 8:
      colornow = COLOR_CYAN;
    break;
    case 9:
      colornow = COLOR_MAGENTA;
    break;
    case 10:
      colornow = COLOR_WHITE;
    break;
    case 11:
      colornow = COLOR_BLACK;
    break;
    case 12:
      colornow = COLOR_ORANGE;
    break;
    case 13:
      colornow = COLOR_PURPLE;
    break;
    case 14:
      colornow = COLOR_PINK;
    break;
    case 15:
      colornow = COLOR_LIME;
    break;
	  case 16:
      colornow = COLOR_TEAL;
    break;
    case 17:
      colornow = COLOR_GOLD;
    break;
    case 18:
      colornow = COLOR_NAVY;
    break;
    case 19:
      colornow = COLOR_CORAL;
    break;
    case 20:
      colornow = COLOR_GRAY;
    break;
  }
  updateLEDs(colornow, indx_effect, 60);
  numofSEL_pg3 = 0;
}
