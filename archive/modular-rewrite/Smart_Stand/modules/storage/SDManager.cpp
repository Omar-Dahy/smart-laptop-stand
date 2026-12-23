#include "SDManager.h"
#include "../../config/pins.h"

SDManager::SDManager() : wavCount(0) {}

bool SDManager::begin() {
    // Try to initialize SD card with retries
    if (!SD.begin(SD_CS, SPI, 12000000)) {
        Serial.println("SD not ready!");
        return false;
    }
    return true;
}

void SDManager::scanWavFiles() {
    wavCount = 0;

    if (!begin()) return;

    // Open root directory
    File root = SD.open("/");
    File file = root.openNextFile();

    // Scan for WAV files
    while (file && wavCount < MAX_FILES) {
        String name = file.name();
        if (name.endsWith(".wav")) {
            // Remove leading slash if present
            if (name.startsWith("/")) name = name.substring(1);
            wavFiles[wavCount++] = name;
        }
        file = root.openNextFile();
    }
}

String* SDManager::getWavFiles() {
    return wavFiles;
}

int SDManager::getWavCount() {
    return wavCount;
}
