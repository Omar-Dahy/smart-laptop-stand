#include <WiFi.h>
#include <WebServer.h>
#include <SPI.h>
#include <SD.h>
#include <driver/i2s.h>
#include <Wire.h>
#include <U8g2lib.h>


#define LOOP_THRESHOLD 4096  // نفس حجم البافر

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

#define ROT_A 33
#define ROT_B 32
#define ROT_BTN 27

// ===== Web =====
WebServer server(80);
const char* ssid = "ESP32_AP";
const char* password = "REPLACE_WITH_AP_PASSWORD";

// ===== Audio =====
File audioFile;
File uploadFile;
String selectedFile = "";
bool isPlaying = false;
bool isPaused = false;
int playCount = 0;

// ===== OLED =====
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, OLED_SCL, OLED_SDA);

// ===== Encoder =====
volatile int encoderPos = 0;
int lastRotA = HIGH;
int lastRotB = HIGH;
int lastButtonState = HIGH;

// ===== Files =====
#define MAX_FILES 50
String wavFiles[MAX_FILES];
int wavCount = 0;
int currentIndex = 0;
int listOffset = 0;

// ===== SD check =====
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

    Serial.printf("WAV Info -> SR: %lu | CH: %d | Bits: %d\n", sampleRate, channels, bitsPerSample);

    i2s_set_clk(I2S_PORT, sampleRate, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_MONO);

    file.seek(44); // start of PCM data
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
    encoderPos = 0;
    currentIndex = 0;
    listOffset = 0;
}

// ===== Encoder ISR =====
void IRAM_ATTR readEncoder() {
    int rotA = digitalRead(ROT_A);
    int rotB = digitalRead(ROT_B);

    if (rotA != lastRotA) {
        if (rotA == rotB) encoderPos++;
        else encoderPos--;

        encoderPos = constrain(encoderPos, 0, wavCount - 1);
        currentIndex = encoderPos;

        if (currentIndex >= listOffset + 6) listOffset = currentIndex - 5;
        if (currentIndex < listOffset) listOffset = currentIndex;
    }
    lastRotA = rotA;
    lastRotB = rotB;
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
        u8g2.clearBuffer();
        u8g2.setCursor(0, 30);
        u8g2.print("Uploading...");
        u8g2.sendBuffer();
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
    if (audioFile) audioFile.close();
    isPlaying = false;
    isPaused = false;
    handleRoot();
}

// ===== Setup =====
void setup() {
    Serial.begin(115200);

    SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
    int attempts = 0;
    while (!SD.begin(SD_CS, SPI, 12000000) && attempts < 3) {
        Serial.println("SD init failed, retrying...");
        attempts++;
        delay(500);
    }
    if (attempts >= 3) {
        Serial.println("SD init failed after 3 attempts!");
        while (1);
    }
    pinMode(SD_CS, OUTPUT);
    digitalWrite(SD_CS, HIGH);

    scanSD();

    WiFi.softAP(ssid, password);
    Serial.println(WiFi.softAPIP());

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
        .dma_buf_len = 1024,
        .use_apll = false,
        .fixed_mclk = 0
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
    attachInterrupt(digitalPinToInterrupt(ROT_A), readEncoder, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ROT_B), readEncoder, CHANGE);
}

// ===== Loop =====
unsigned long lastSDCheck = 0;
const unsigned long sdCheckInterval = 2000;

void loop() {
    server.handleClient();

    int btn = digitalRead(ROT_BTN);
    if (btn == LOW && lastButtonState == HIGH) {
        if (wavCount > 0) {
            selectedFile = "/" + wavFiles[currentIndex];
            if (!checkSD()) return;
            if (audioFile) audioFile.close();
            audioFile = SD.open(selectedFile);
            if (audioFile && setupWav(audioFile)) {
                isPlaying = true;
                isPaused = false;
                playCount = 0;
            }
        }
        delay(150);
    }
    lastButtonState = btn;

    // ===== Audio playback =====
    if (isPlaying && !isPaused && audioFile) {
        static uint8_t buffer[4096];
        size_t bytesRead = audioFile.read(buffer, sizeof(buffer));
        if (bytesRead == 0) {
            Serial.println("SD read error, stopping audio...");

            // اقفل الملف
            if (audioFile) {
                audioFile.close();
            }
            // وقف I2S فورًا
            i2s_stop(I2S_PORT);
            i2s_zero_dma_buffer(I2S_PORT);  // امسح أي صوت متبقي

            isPlaying = false;
            isPaused = true;

            return;
        }
        size_t written;
        i2s_write(I2S_PORT, buffer, bytesRead, &written, portMAX_DELAY);

        if (audioFile.available() <= LOOP_THRESHOLD) {
            // اقرأ الجزء الأخير
            size_t remaining = audioFile.available();
            if (remaining > 0) {
                audioFile.read(buffer, remaining);
                memset(buffer + remaining, 0, sizeof(buffer) - remaining);

                size_t written;
                i2s_write(I2S_PORT, buffer, sizeof(buffer), &written, portMAX_DELAY);
            }

            // جهز الملف من الأول فورًا
            audioFile.seek(44);
            playCount++;

            return; // مهم جدا
        }
    }

    // ===== OLED =====
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB08_tr);
    for (int i = 0; i < 6; i++) {
        int fileIndex = listOffset + i;
        if (fileIndex >= wavCount) break;
        u8g2.setCursor(0, 12 + i * 10);
        if (fileIndex == currentIndex) u8g2.print("> ");
        else u8g2.print("  ");
        u8g2.print(wavFiles[fileIndex]);
    }
    if (listOffset > 0) u8g2.drawStr(110, 10, "^");
    if (listOffset + 6 < wavCount) u8g2.drawStr(110, 60, "v");
    u8g2.sendBuffer();

    // ===== SD auto-check =====
    if (millis() - lastSDCheck > sdCheckInterval) {
        lastSDCheck = millis();
        if (!checkSD()) {
            Serial.println("SD card disconnected!");
            isPaused = true;
        }
    }
}
