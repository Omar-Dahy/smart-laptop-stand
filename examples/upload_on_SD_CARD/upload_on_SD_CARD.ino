#include <WiFi.h>
#include <WebServer.h>
#include <SPI.h>
#include <SD.h>

#define SD_CS 5
WebServer server(80);

const char* ssid = "ESP32_AP";
const char* password = "REPLACE_WITH_AP_PASSWORD";

String getFileList() {
  String list = "<ul>";
  File root = SD.open("/");
  File file = root.openNextFile();
  while (file) {
    list += "<li><a href='/files/";
    list += file.name();
    list += "'>";
    list += file.name();
    list += "</a></li>";
    file = root.openNextFile();
  }
  list += "</ul>";
  return list;
}

void handleRoot() {
  String html = "<!DOCTYPE html><html><body>";
  html += "<h2>ESP32 SD Audio Upload</h2>";

  html += "<h3>Upload Audio File</h3>";
  html += "<form method='POST' action='/upload' enctype='multipart/form-data'>";
  html += "<input type='file' name='audio'><input type='submit' value='Upload'>";
  html += "</form>";

  html += "<h3>Files on SD</h3>";
  html += getFileList();

  html += "</body></html>";
  server.send(200, "text/html", html);
}

void handleUpload() {
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    String filename = "/" + upload.filename;
    SD.remove(filename);
    File file = SD.open(filename, FILE_WRITE);
    if (file) file.close();
    Serial.print("Start upload: "); Serial.println(filename);
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    File file = SD.open("/" + upload.filename, FILE_APPEND);
    if (file) {
      file.write(upload.buf, upload.currentSize);
      file.close();
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    Serial.print("Upload finished: "); Serial.println(upload.filename);
    handleRoot();  // refresh page with updated file list
  }
}

void handleFileServe() {
  String path = server.uri();
  path.replace("/files/", "/");
  if (SD.exists(path)) {
    File file = SD.open(path, FILE_READ);
    server.streamFile(file, "application/octet-stream");
    file.close();
  } else {
    server.send(404, "text/plain", "File not found");
  }
}

void setup() {
  Serial.begin(115200);
  if (!SD.begin(SD_CS)) {
    Serial.println("SD card init failed!");
    return;
  }

  WiFi.softAP(ssid, password);
  Serial.println("Access Point started");
  Serial.print("IP address: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/upload", HTTP_POST, [](){}, handleUpload);
  server.on("/files/", HTTP_GET, handleFileServe);
  server.onNotFound([]() {
    server.send(404, "text/plain", "Not found");
  });

  server.begin();
}

void loop() {
  server.handleClient();
}
