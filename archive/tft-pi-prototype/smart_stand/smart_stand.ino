#include <WiFi.h>
#include <WebServer.h>
#include <EEPROM.h>
#include <TFT_eSPI.h>
#include "webPage.h"

TFT_eSPI tft = TFT_eSPI();

const char* ap_ssid = "Smart Stand";
String ap_password = "REPLACE_WITH_AP_PASSWORD";

WebServer server(80);

// ===== Pins =====
#define BUTTON_PIN  27   // Active LOW
#define BUZZER_PIN  26   // Active HIGH
const int ledPin = 2;

// ===== Screen settings =====
#define SCREEN_W 240
#define SCREEN_H 240
#define LINE_H 24
#define MAX_LINES (SCREEN_H / LINE_H)

// ===== States =====
bool lastBtnState = HIGH;
bool alarmState = false;
bool wifiStatusSent = false;

#define BUZZER_HIGH  LOW
#define BUZZER_LOW HIGH

// EEPROM layout
#define EEPROM_SIZE 150
#define WIFI_FLAG_ADDR 0
#define SSID_ADDR 1
#define PASS_ADDR 33
#define AP_FLAG_ADDR 65
#define AP_PASS_ADDR 66

// ===== TFT Functions =====
void clearScreen() {
  tft.fillScreen(TFT_BLACK);
}

void drawLine(int line, String text) {
  if (line < 0 || line >= MAX_LINES) return;

  int y = line * LINE_H;

  tft.fillRect(0, y, SCREEN_W, LINE_H, TFT_BLACK);

  tft.setTextFont(4);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setCursor(0, y);

  tft.print(text);
}

void displayWiFiStatus() {
  clearScreen();

  drawLine(0, "=== WiFi Status ===");

  if (WiFi.status() == WL_CONNECTED) {
    drawLine(1, "WiFi: Connected");
    drawLine(2, "SSID: " + WiFi.SSID());

    String ip = WiFi.localIP().toString();
    if (ip.length() > 18) {
      drawLine(3, "IP:");
      drawLine(4, ip);
    } else {
      drawLine(3, "IP: " + ip);
    }
  } else {
    drawLine(1, "WiFi: Not Connected");
    drawLine(2, "AP Mode Active");
    drawLine(3, "SSID: Smart Stand");
    drawLine(4, "IP: " + WiFi.softAPIP().toString());
  }
}

void handleCommand(String cmd) {
  cmd.trim();

  // ===== CLEAR SCREEN =====
  if (cmd == "CLEAR") {
    clearScreen();
    return;
  }

  // ===== BUZZER ON =====
  if (cmd == "BUZZER_ON") {
    alarmState = false;
    digitalWrite(BUZZER_PIN, BUZZER_HIGH);
    return;
  }

  // ===== BUZZER OFF =====
  if (cmd == "BUZZER_OFF") {
    alarmState = false;
    digitalWrite(BUZZER_PIN, BUZZER_LOW);
    return;
  }

  // ===== ALARM TOGGLE =====
  if (cmd == "ALARM_TOGGLE") {
    alarmState = !alarmState;
    return;
  }

  // ===== REQUEST WIFI STATUS =====
  if (cmd == "GET_WIFI_STATUS") {
    sendWiFiCredentials();
    return;
  }

  // ===== LINE:TEXT =====
  int sep = cmd.indexOf(':');
  if (sep == -1) return;

  int line = cmd.substring(0, sep).toInt();
  String text = cmd.substring(sep + 1);

  drawLine(line, text);
}

// ===== WiFi Functions =====
void blinkLED(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(ledPin, HIGH);
    delay(300);
    digitalWrite(ledPin, LOW);
    delay(300);
  }
}

void saveWiFi(String ssid, String pass) {
  EEPROM.write(WIFI_FLAG_ADDR, 1);

  for (int i = 0; i < 32; i++) {
    EEPROM.write(SSID_ADDR + i, i < ssid.length() ? ssid[i] : 0);
  }

  for (int i = 0; i < 32; i++) {
    EEPROM.write(PASS_ADDR + i, i < pass.length() ? pass[i] : 0);
  }

  EEPROM.commit();
}

void readWiFi(String &ssid, String &pass) {
  char s[33];
  char p[33];

  for (int i = 0; i < 32; i++) s[i] = EEPROM.read(SSID_ADDR + i);
  for (int i = 0; i < 32; i++) p[i] = EEPROM.read(PASS_ADDR + i);

  s[32] = '\0';
  p[32] = '\0';

  ssid = String(s);
  pass = String(p);
}

void clearWiFi() {
  EEPROM.write(WIFI_FLAG_ADDR, 0);
  for (int i = 0; i < 32; i++) {
    EEPROM.write(SSID_ADDR + i, 0);
    EEPROM.write(PASS_ADDR + i, 0);
  }
  EEPROM.commit();
}

void sendWiFiCredentials() {
  if (WiFi.status() == WL_CONNECTED) {
    String ssid = WiFi.SSID();
    String pass = "";

    // Read password from EEPROM
    String storedSSID;
    readWiFi(storedSSID, pass);

    String ip = WiFi.localIP().toString();

    // Send credentials to Raspberry Pi
    Serial.println("WIFI_CREDENTIALS:" + ssid + "," + pass + "," + ip);
    Serial.println("ESP_STATUS:CONNECTED");
  } else {
    Serial.println("ESP_STATUS:DISCONNECTED");
  }
}

// ===== Web Handlers =====
void handleRoot() {
  server.send(200, "text/html", htmlPage);
}

void handleStatus() {
  bool connected = WiFi.status() == WL_CONNECTED;
  String ssid = connected ? WiFi.SSID() : "";
  String ip = connected ? WiFi.localIP().toString() : "";

  String json = "{ \"connected\": " + String(connected ? "true" : "false") +
                ", \"ssid\": \"" + ssid +
                "\", \"ip\": \"" + ip + "\" }";

  server.send(200, "application/json", json);
}

void handleConnect() {
  if (server.hasArg("ssid") && server.hasArg("password")) {

    String ssid = server.arg("ssid");
    String password = server.arg("password");

    drawLine(6, "Connecting...");
    drawLine(7, ssid);

    WiFi.disconnect(true);
    delay(100);

    WiFi.mode(WIFI_AP_STA);
    WiFi.begin(ssid.c_str(), password.c_str());

    int attempts = 0;
    bool connected = false;

    while (attempts < 20) {
      if (WiFi.status() == WL_CONNECTED) {
        connected = true;
        break;
      }
      delay(500);
      attempts++;
    }

    if (connected) {
      blinkLED(5);
      saveWiFi(ssid, password);

      String msg = "Connected! IP: " + WiFi.localIP().toString();
      server.send(200, "text/plain", msg);

      // Display status on screen
      displayWiFiStatus();

      // Send credentials to Raspberry Pi
      wifiStatusSent = false; // Reset flag to resend

    } else {
      server.send(200, "text/plain", "Connection Failed");
      drawLine(6, "Connection Failed!");
      drawLine(7, "");
    }

  } else {
    server.send(400, "text/plain", "Missing parameters");
  }
}

void handleDisconnect() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFi.disconnect();
    blinkLED(3);
    clearWiFi();
    server.send(200, "text/plain", "Disconnected and cleared saved WiFi");

    displayWiFiStatus();
    wifiStatusSent = false;
    Serial.println("ESP_STATUS:DISCONNECTED");

  } else {
    server.send(200, "text/plain", "Not connected");
  }
}

void tryAutoConnect() {
  if (EEPROM.read(WIFI_FLAG_ADDR) != 1) {
    drawLine(6, "No saved WiFi");
    return;
  }

  String ssid, pass;
  readWiFi(ssid, pass);

  if (ssid.length() == 0) {
    drawLine(6, "No saved WiFi");
    return;
  }

  drawLine(6, "Auto-connecting...");
  drawLine(7, ssid);

  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());

  int attempts = 0;

  while (attempts < 20) {
    if (WiFi.status() == WL_CONNECTED) {
      blinkLED(5);
      Serial.println("Auto Connected to: " + ssid);
      displayWiFiStatus();
      return;
    }
    delay(500);
    attempts++;
  }

  drawLine(6, "Auto-connect failed");
  drawLine(7, "Use AP mode");
  Serial.println("Auto Connect Failed");
}

// ===== Setup =====
void setup() {
  Serial.begin(115200);

  // Initialize pins
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, BUZZER_LOW);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  // Initialize TFT
  tft.init();
  tft.setRotation(0);
  clearScreen();

  drawLine(0, "Smart Stand");
  drawLine(1, "Booting...");
  delay(500);

  // Initialize EEPROM
  EEPROM.begin(EEPROM_SIZE);

  // Start AP
  drawLine(2, "Starting AP...");
  WiFi.softAP(ap_ssid, ap_password.c_str());

  drawLine(3, "AP: Smart Stand");
  drawLine(4, "IP: " + WiFi.softAPIP().toString());
  delay(1000);

  // Try auto-connect
  drawLine(5, "");
  tryAutoConnect();

  // Start web server
  server.on("/", handleRoot);
  server.on("/connect", handleConnect);
  server.on("/disconnect", handleDisconnect);
  server.on("/status", handleStatus);

  server.begin();

  Serial.println("ESP_READY");

  delay(2000);
}

// ===== Loop =====
unsigned long lastWiFiCheck = 0;
const unsigned long wifiCheckInterval = 5000; // Check every 5 seconds

void loop() {
  // Handle web server
  server.handleClient();

  // ===== Serial input from Raspberry Pi =====
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    handleCommand(cmd);
  }

  // ===== Button (ACTIVE LOW) =====
  bool btn = digitalRead(BUTTON_PIN);

  if (btn != lastBtnState) {
    lastBtnState = btn;

    if (btn == LOW) Serial.println("BTN:0");  // pressed
    else Serial.println("BTN:1");             // released
  }

  // ===== Alarm mode =====
  if (alarmState) {
    digitalWrite(BUZZER_PIN, BUZZER_HIGH);
    delay(120);
    digitalWrite(BUZZER_PIN, BUZZER_LOW);
    delay(120);
  }

  // ===== Send WiFi status periodically =====
  unsigned long currentMillis = millis();
  if (currentMillis - lastWiFiCheck >= wifiCheckInterval) {
    lastWiFiCheck = currentMillis;

    if (WiFi.status() == WL_CONNECTED && !wifiStatusSent) {
      sendWiFiCredentials();
      wifiStatusSent = true;
    } else if (WiFi.status() != WL_CONNECTED && wifiStatusSent) {
      Serial.println("ESP_STATUS:DISCONNECTED");
      wifiStatusSent = false;
    }
  }
}
