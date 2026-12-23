#include <WiFi.h>
#include <WebServer.h>
#include <SPI.h>
#include <SD.h>
#include <driver/i2s.h>

#define SD_CS 5
#define I2S_DOUT 22
#define I2S_BCLK 26
#define I2S_LRC  25
#define I2S_PORT I2S_NUM_0

WebServer server(80);
const char* ssid = "ESP32_AP";
const char* password = "REPLACE_WITH_AP_PASSWORD";

File audioFile;
File uploadFile;

String selectedFile = "";
bool isPlaying = false;
bool isPaused = false;

//===== HTML =====
String getFileList() {
  String html = "<ul>";
  File root = SD.open("/");
  File file = root.openNextFile();

  while (file) {
    String name = file.name();
    // فلترة WAV فقط
    if (name.endsWith(".wav")) {
      html += "<li>";
      html += name;
      html += " <a href='/play?file=" + name + "'>Play</a>";
      html += "</li>";
    }
    file = root.openNextFile();
  }

  html += "</ul>";
  return html;
}

void handleRoot() {
  String html = "<!DOCTYPE html><html><body>";
  html += "<h2>ESP32 Audio Player</h2>";

  html += "<h3>Upload WAV File</h3>";
  html += "<form method='POST' action='/upload' enctype='multipart/form-data'>";
  html += "<input type='file' name='audio'><input type='submit' value='Upload'></form>";

  html += "<h3>Controls</h3>";
  html += "<a href='/pause'><button>Pause / Resume</button></a> ";
  html += "<a href='/stop'><button>Stop</button></a>";

  html += "<h3>Files</h3>";
  html += getFileList();

  html += "</body></html>";
  server.send(200, "text/html", html);
}

//===== Upload =====
void handleUpload() {
  HTTPUpload& upload = server.upload();

  if (upload.status == UPLOAD_FILE_START) {
    String filename = "/" + upload.filename;
    SD.remove(filename);
    uploadFile = SD.open(filename, FILE_WRITE);
    Serial.println("Upload start: " + filename);
  }
  else if (upload.status == UPLOAD_FILE_WRITE) {
    if (uploadFile) {
      uploadFile.write(upload.buf, upload.currentSize);
      uploadFile.flush();
    }
  }
  else if (upload.status == UPLOAD_FILE_END) {
    if (uploadFile) {
      uploadFile.close();
      Serial.println("Upload finished: " + upload.filename);
    }
    handleRoot();
  }
}

//===== Play =====
void handlePlay() {
  if (server.hasArg("file")) {
    selectedFile = "/" + server.arg("file");

    if (audioFile) audioFile.close();
    audioFile = SD.open(selectedFile, FILE_READ);

    if (audioFile) {
      audioFile.seek(44); // skip WAV header
      isPlaying = true;
      isPaused = false;
      Serial.println("Playing: " + selectedFile);
    }
  }
  handleRoot();
}

//===== Pause / Resume =====
void handlePause() {
  if (isPlaying) {
    isPaused = !isPaused;
    Serial.println(isPaused ? "Paused" : "Resumed");
  }
  handleRoot();
}

//===== Stop =====
void handleStop() {
  if (audioFile) audioFile.close();
  isPlaying = false;
  isPaused = false;
  Serial.println("Stopped");
  handleRoot();
}

//===== I2S setup =====
void i2sSetup() {
  i2s_config_t config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = 22050,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_I2S,
    .intr_alloc_flags = 0,
    .dma_buf_count = 12,
    .dma_buf_len = 1024,
    .use_apll = false
  };

  i2s_pin_config_t pins = {
    .bck_io_num = I2S_BCLK,
    .ws_io_num = I2S_LRC,
    .data_out_num = I2S_DOUT,
    .data_in_num = I2S_PIN_NO_CHANGE
  };

  i2s_driver_install(I2S_PORT, &config, 0, NULL);
  i2s_set_pin(I2S_PORT, &pins);
}

//===== Setup =====
void setup() {
  Serial.begin(115200);

  if (!SD.begin(SD_CS)) {
    Serial.println("SD initialization failed!");
    return;
  }

  WiFi.softAP(ssid, password);
  Serial.println("Access Point started. IP: " + WiFi.softAPIP().toString());

  server.on("/", handleRoot);
  server.on("/upload", HTTP_POST, [](){}, handleUpload);
  server.on("/play", handlePlay);
  server.on("/pause", handlePause);
  server.on("/stop", handleStop);

  server.begin();
  i2sSetup();
}

//===== Loop =====
void loop() {
  server.handleClient();

  if (isPlaying && !isPaused) {
    static uint8_t buffer[4096];
    size_t bytesRead = audioFile.read(buffer, sizeof(buffer));

    if (bytesRead > 0) {
      size_t written;
      i2s_write(I2S_PORT, buffer, bytesRead, &written, portMAX_DELAY);
    } else {
      // نهاية الملف → توقف نهائي
      audioFile.close();
      isPlaying = false;
      isPaused = false;
      Serial.println("Playback finished (no repeat)");
    }
  }
}
