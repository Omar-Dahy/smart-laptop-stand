#ifndef WEB_SERVER_MANAGER_H
#define WEB_SERVER_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <SD.h>
#include "../../config/config.h"

// Forward declaration
class AudioPlayer;
class SDManager;

/**
 * @brief Manages WiFi AP and web server for remote control
 */
class WebServerManager {
public:
    /**
     * @brief Constructor
     * @param audioPlayer Pointer to audio player instance
     * @param sdManager Pointer to SD manager instance
     */
    WebServerManager(AudioPlayer* audioPlayer, SDManager* sdManager);

    /**
     * @brief Initialize WiFi AP and web server
     */
    void begin();

    /**
     * @brief Handle client requests (call in loop)
     */
    void handleClient();

private:
    WebServer server;              // Web server instance
    AudioPlayer* audioPlayer;      // Pointer to audio player
    SDManager* sdManager;          // Pointer to SD manager
    File uploadFile;               // File being uploaded

    /**
     * @brief Generate HTML file list
     * @return HTML string with file list
     */
    String getFileListHTML();

    /**
     * @brief Web request handlers
     */
    void handleRoot();
    void handleUpload();
    void handlePlay();
    void handlePause();
    void handleStop();
};

#endif // WEB_SERVER_MANAGER_H
