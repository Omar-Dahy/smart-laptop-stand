#include "AudioPlayer.h"

AudioPlayer::AudioPlayer()
    : isPlaying(false), isPaused(true), volume(50), playCount(0) {}

void AudioPlayer::begin() {
    // Configure I2S interface
    i2s_config_t config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = 22050,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_I2S,
        .intr_alloc_flags = 0,
        .dma_buf_count = 16,
        .dma_buf_len = 1024
    };

    // Configure I2S pins
    i2s_pin_config_t pins = {
        .bck_io_num = I2S_BCLK,
        .ws_io_num = I2S_LRC,
        .data_out_num = I2S_DOUT,
        .data_in_num = I2S_PIN_NO_CHANGE
    };

    // Install I2S driver and set pins
    i2s_driver_install(I2S_PORT, &config, 0, NULL);
    i2s_set_pin(I2S_PORT, &pins);
}

bool AudioPlayer::setupWav(File &file) {
    if (!file) return false;

    uint16_t channels;
    uint32_t sampleRate;
    uint16_t bitsPerSample;

    // Read WAV header information
    file.seek(22); file.read((uint8_t*)&channels, 2);
    file.seek(24); file.read((uint8_t*)&sampleRate, 4);
    file.seek(34); file.read((uint8_t*)&bitsPerSample, 2);

    // Validate WAV format (must be 16-bit mono)
    if (bitsPerSample != 16 || channels != 1) {
        Serial.println("Unsupported WAV: must be 16-bit mono");
        return false;
    }

    // Set I2S clock for this sample rate
    i2s_set_clk(I2S_PORT, sampleRate, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_MONO);

    // Skip to audio data (after 44-byte header)
    file.seek(44);
    return true;
}

bool AudioPlayer::play(String filename) {
    stop();

    selectedFile = filename;

    // Check SD card availability
    if (!SD.begin(SD_CS, SPI, 12000000)) return false;

    // Close any previously open file
    if (audioFile) audioFile.close();

    // Open new file
    audioFile = SD.open(selectedFile);

    // Setup and start playback
    if (audioFile && setupWav(audioFile)) {
        i2s_start(I2S_PORT);
        isPlaying = true;
        isPaused = false;
        playCount = 0;
        return true;
    }

    return false;
}

void AudioPlayer::stop() {
    // Close file and stop I2S
    if (audioFile) audioFile.close();
    i2s_stop(I2S_PORT);
    i2s_zero_dma_buffer(I2S_PORT);  // Clear DMA buffer
    i2s_start(I2S_PORT);            // Restart for next playback
    isPlaying = false;
    isPaused = true;
}

void AudioPlayer::togglePause() {
    if (!isPlaying) return;

    isPaused = !isPaused;

    if (isPaused) {
        // Stop I2S and clear buffer
        i2s_stop(I2S_PORT);
        i2s_zero_dma_buffer(I2S_PORT);
    } else {
        // Resume I2S
        i2s_start(I2S_PORT);
    }
}

void AudioPlayer::handlePlayback() {
    // Only process if playing and not paused
    if (!isPlaying || isPaused || !audioFile) return;

    static uint8_t buffer[4096];

    // Read audio data from file
    size_t bytesRead = audioFile.read(buffer, sizeof(buffer));

    // If no data, loop the file
    if (bytesRead == 0) {
        audioFile.close();
        i2s_stop(I2S_PORT);
        i2s_zero_dma_buffer(I2S_PORT);
        isPlaying = false;
        isPaused = true;
        return;
    }

    // Apply volume scaling to audio samples
    int16_t* samples = (int16_t*)buffer;
    int sampleCount = bytesRead / 2;
    for (int i = 0; i < sampleCount; i++) {
        samples[i] = (samples[i] * volume) / 100;
    }

    // Write processed audio to I2S
    size_t written;
    i2s_write(I2S_PORT, buffer, bytesRead, &written, portMAX_DELAY);

    // Check if near end of file to loop
    if (audioFile.available() <= LOOP_THRESHOLD) {
        stop();

        // Restart the same file
        audioFile = SD.open(selectedFile);
        if (audioFile && setupWav(audioFile)) {
            i2s_start(I2S_PORT);
            isPlaying = true;
            isPaused = false;
            playCount++;
        }
    }
}

void AudioPlayer::setVolume(int vol) {
    volume = constrain(vol, 0, 100);
}

int AudioPlayer::getVolume() {
    return volume;
}

bool AudioPlayer::isCurrentlyPlaying() {
    return isPlaying;
}

bool AudioPlayer::isCurrentlyPaused() {
    return isPaused;
}

int AudioPlayer::getPlayCount() {
    return playCount;
}

String AudioPlayer::getCurrentFile() {
    return selectedFile;
}
