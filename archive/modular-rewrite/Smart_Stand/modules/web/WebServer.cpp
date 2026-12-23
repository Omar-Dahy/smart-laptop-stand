#include "WebServer.h"
#include "../audio/AudioPlayer.h"
#include "../storage/SDManager.h"

WebServerManager::WebServerManager(AudioPlayer* ap, SDManager* sd)
    : server(80), audioPlayer(ap), sdManager(sd) {}

void WebServerManager::begin() {
    // Start WiFi Access Point
    WiFi.softAP(WIFI_SSID, WIFI_PASSWORD);

    // Register web server routes
    server.on("/", [this](){ this->handleRoot(); });
    server.on("/upload", HTTP_POST, [this](){ this->handleRoot(); }, [this](){ this->handleUpload(); });
    server.on("/play", [this](){ this->handlePlay(); });
    server.on("/pause", [this](){ this->handlePause(); });
    server.on("/stop", [this](){ this->handleStop(); });

    // Start web server
    server.begin();
}

void WebServerManager::handleClient() {
    server.handleClient();
}

String WebServerManager::getFileListHTML() {
    String html = "<ul>";
    String* wavFiles = sdManager->getWavFiles();
    int wavCount = sdManager->getWavCount();

    for (int i = 0; i < wavCount; i++) {
        html += "<li>" + wavFiles[i] + " <a href='/play?file=" + wavFiles[i] + "'>Play</a></li>";
    }

    html += "</ul>";
    return html;
}

void WebServerManager::handleRoot() {
    String html = "<html><body>";
    html += "<h2>ESP32 Audio Player</h2>";
    html += "<form method='POST' action='/upload' enctype='multipart/form-data'>";
    html += "<input type='file' name='audio'><input type='submit'></form>";
    html += "<br><a href='/pause'><button>Pause/Resume</button></a>";
    html += "<a href='/stop'><button>Stop</button></a>";
    html += "<p>Play Count: " + String(audioPlayer->getPlayCount()) + "</p>";
    html += getFileListHTML();
    html += "</body></html>";

    server.send(200, "text/html", html);
}

void WebServerManager::handleUpload() {
    HTTPUpload& upload = server.upload();

    if (upload.status == UPLOAD_FILE_START) {
        // Start new upload
        String filename = "/" + upload.filename;
        SD.remove(filename);
        uploadFile = SD.open(filename, FILE_WRITE);

    } else if (upload.status == UPLOAD_FILE_WRITE) {
        // Write chunk
        if (uploadFile) {
            uploadFile.write(upload.buf, upload.currentSize);
        }

    } else if (upload.status == UPLOAD_FILE_END) {
        // Finish upload
        if (uploadFile) uploadFile.close();

        // Rescan SD card
        sdManager->scanWavFiles();
        handleRoot();
    }
}

void WebServerManager::handlePlay() {
    if (server.hasArg("file")) {
        String filename = "/" + server.arg("file");
        audioPlayer->play(filename);
    }
    handleRoot();
}

void WebServerManager::handlePause() {
    audioPlayer->togglePause();
    handleRoot();
}

void WebServerManager::handleStop() {
    audioPlayer->stop();
    handleRoot();
}
