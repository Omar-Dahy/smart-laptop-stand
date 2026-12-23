#ifndef SD_MANAGER_H
#define SD_MANAGER_H

#include <Arduino.h>
#include <SD.h>
#include "../../config/config.h"

/**
 * @brief Manages SD card operations and WAV file scanning
 */
class SDManager {
public:
    /**
     * @brief Constructor
     */
    SDManager();

    /**
     * @brief Initialize SD card
     * @return true if successful, false otherwise
     */
    bool begin();

    /**
     * @brief Scan SD card for WAV files
     */
    void scanWavFiles();

    /**
     * @brief Get list of WAV files
     * @return Pointer to array of file names
     */
    String* getWavFiles();

    /**
     * @brief Get count of WAV files
     * @return Number of WAV files found
     */
    int getWavCount();

private:
    String wavFiles[MAX_FILES];  // Array of WAV file names
    int wavCount;                // Number of WAV files found
};

#endif // SD_MANAGER_H
