#include <WiFi.h>
#include <WebServer.h>
#include <EEPROM.h>
#include "webPage.h"

const char* ap_ssid = "Smart Stand";
String ap_password = "REPLACE_WITH_AP_PASSWORD";

WebServer server(80);

const int ledPin = 2;

// EEPROM layout
#define EEPROM_SIZE 150

#define WIFI_FLAG_ADDR 0
#define SSID_ADDR 1
#define PASS_ADDR 33

#define AP_FLAG_ADDR 65
#define AP_PASS_ADDR 66

// -------- Blink Function --------
void blinkLED(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(ledPin, HIGH);
    delay(300);
    digitalWrite(ledPin, LOW);
    delay(300);
  }
}

// -------- Save WiFi --------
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

// -------- Read WiFi --------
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

// -------- Save AP Password --------
void saveAPPassword(String pass) {
  EEPROM.write(AP_FLAG_ADDR, 1);

  for (int i = 0; i < 32; i++) {
    EEPROM.write(AP_PASS_ADDR + i, i < pass.length() ? pass[i] : 0);
  }

  EEPROM.commit();
}

// -------- Read AP Password --------
void readAPPassword() {
  if (EEPROM.read(AP_FLAG_ADDR) != 1) return;

  char p[33];
  for (int i = 0; i < 32; i++) {
    p[i] = EEPROM.read(AP_PASS_ADDR + i);
  }
  p[32] = '\0';

  String saved = String(p);

  if (saved.length() == 8) {
    ap_password = saved;
  }
}

// -------- Root Page --------
void handleRoot() {
  server.send(200, "text/html", htmlPage);
}

// -------- Status --------
void handleStatus() {
  bool connected = WiFi.status() == WL_CONNECTED;
  String ssid = connected ? WiFi.SSID() : "";
  String ip = connected ? WiFi.localIP().toString() : "";

  String json = "{ \"connected\": " + String(connected ? "true" : "false") +
                ", \"ssid\": \"" + ssid +
                "\", \"ip\": \"" + ip + "\" }";

  server.send(200, "application/json", json);
}

// -------- Connect --------
void handleConnect() {
  if (server.hasArg("ssid") && server.hasArg("password")) {

    String ssid = server.arg("ssid");
    String password = server.arg("password");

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

    } else {
      server.send(200, "text/plain", "Connection Failed");
    }

  } else {
    server.send(400, "text/plain", "Missing parameters");
  }
}

// -------- Clear WiFi from EEPROM --------
void clearWiFi() {
  EEPROM.write(WIFI_FLAG_ADDR, 0); // مسح العلامة
  for (int i = 0; i < 32; i++) {
    EEPROM.write(SSID_ADDR + i, 0);
    EEPROM.write(PASS_ADDR + i, 0);
  }
  EEPROM.commit();
}

// -------- Disconnect --------
void handleDisconnect() {
  if (WiFi.status() == WL_CONNECTED) {
    WiFi.disconnect();
    blinkLED(3);
    clearWiFi();
    server.send(200, "text/plain", "Disconnected and cleared saved WiFi");
  } else {
    server.send(200, "text/plain", "Not connected");
  }
}

// -------- Disable AP --------
void disableAP() {
  WiFi.softAPdisconnect(true);
}

// -------- Set AP Password --------
void handleSetAP() {
  if (server.hasArg("pass")) {

    String newPass = server.arg("pass");

    if (newPass.length() != 8) {
      server.send(200, "text/plain", "AP password must be exactly 8 chars");
      return;
    }

    ap_password = newPass;

    saveAPPassword(newPass);   // save to EEPROM

    WiFi.softAPdisconnect(true);
    delay(200);
    WiFi.softAP(ap_ssid, ap_password.c_str());

    server.send(200, "text/plain", "AP password updated");

  } else {
    server.send(400, "text/plain", "Missing password");
  }
}

// -------- Auto Connect --------
void tryAutoConnect() {
  if (EEPROM.read(WIFI_FLAG_ADDR) != 1) return;

  String ssid, pass;
  readWiFi(ssid, pass);

  if (ssid.length() == 0) return;

  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());

  int attempts = 0;

  while (attempts < 20) {
    if (WiFi.status() == WL_CONNECTED) {
      blinkLED(5);
      Serial.println("Auto Connected to: " + ssid);
      return;
    }
    delay(500);
    attempts++;
  }

  Serial.println("Auto Connect Failed");
}

// -------- Setup --------
void setup() {
  Serial.begin(115200);

  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  EEPROM.begin(EEPROM_SIZE);

  readAPPassword();   // load saved AP password

  WiFi.softAP(ap_ssid, ap_password.c_str());

  tryAutoConnect();

  Serial.print("AP IP Address: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/connect", handleConnect);
  server.on("/disconnect", handleDisconnect);
  server.on("/status", handleStatus);
  server.on("/setap", handleSetAP);

  server.begin();
}

// -------- Loop --------
void loop() {
  server.handleClient();
}
