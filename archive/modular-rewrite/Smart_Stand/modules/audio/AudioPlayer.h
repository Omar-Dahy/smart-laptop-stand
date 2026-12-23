#ifndef AUDIO_PLAYER_H
#define AUDIO_PLAYER_H

#include <Arduino.h>
#include <SD.h>
#include <driver/i2s.h>
#include "../../config/pins.h"
#include "../../config/config.h"

/**
 * @brief Manages audio playback via I2S interface
 */
class AudioPlayer {
public:
    /**
     * @brief Constructor
     */
    AudioPlayer();

    /**
     * @brief Initialize I2S audio subsystem
     */
    void begin();

    /**
     * @brief Setup WAV file for playback
     * @param file Reference to opened WAV file
     * @return true if setup successful, false otherwise
     */
    bool setupWav(File &file);

    /**
     * @brief Play selected audio file
     * @param filename Path to WAV file
     * @return true if playback started, false otherwise
     */
    bool play(String filename);

    /**
     * @brief Stop audio playback
     */
    void stop();

    /**
     * @brief Toggle pause state
     */
    void togglePause();

    /**
     * @brief Handle audio playback (call in loop)
     */
    void handlePlayback();

    /**
     * @brief Set playback volume
     * @param vol Volume level (0-100)
     */
    void setVolume(int vol);

    /**
     * @brief Get current volume
     * @return Current volume level
     */
    int getVolume();

    /**
     * @brief Check if audio is playing
     * @return true if playing, false otherwise
     */
    bool isCurrentlyPlaying();

    /**
     * @brief Check if audio is paused
     * @return true if paused, false otherwise
     */
    bool isCurrentlyPaused();

    /**
     * @brief Get play count (loop iterations)
     * @return Number of times current file has looped
     */
    int getPlayCount();

    /**
     * @brief Get currently playing file
     * @return Filename of current track
     */
    String getCurrentFile();

private:
    File audioFile;          // Currently open audio file
    String selectedFile;     // Path to selected file
    bool isPlaying;          // Playing state flag
    bool isPaused;           // Paused state flag
    int volume;              // Current volume (0-100)
    int playCount;           // Number of loop iterations
};

#endif // AUDIO_PLAYER_H
