#include <driver/i2s.h>
#include "FS.h"
#include "LittleFS.h"

#define I2S_DOUT 22
#define I2S_BCLK 26
#define I2S_LRC  25

#define I2S_PORT I2S_NUM_0

File audioFile;

void setup() {
    Serial.begin(115200);

    // Init filesystem
    if (!LittleFS.begin()) {
        Serial.println("LittleFS mount failed");
        return;
    }

    // Open WAV file
    audioFile = LittleFS.open("/test.wav", "r");
    if (!audioFile) {
        Serial.println("Failed to open file");
        return;
    }

    // Skip WAV header (44 bytes)
    audioFile.seek(44);

    // I2S config
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = 22050,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT, // mono
        .communication_format = I2S_COMM_FORMAT_I2S,
        .intr_alloc_flags = 0,
        .dma_buf_count = 8,
        .dma_buf_len = 512,
        .use_apll = false
    };

    i2s_pin_config_t pin_config = {
        .bck_io_num = I2S_BCLK,
        .ws_io_num = I2S_LRC,
        .data_out_num = I2S_DOUT,
        .data_in_num = I2S_PIN_NO_CHANGE
    };

    // Install driver
    i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
    i2s_set_pin(I2S_PORT, &pin_config);

    Serial.println("Start playing...");
}


void loop() {
    static uint8_t buffer[512];
    size_t bytesRead = audioFile.read(buffer, sizeof(buffer));

    if (bytesRead > 0) {
        size_t bytesWritten;
        i2s_write(I2S_PORT, buffer, bytesRead, &bytesWritten, portMAX_DELAY);
    } else {
        // Finished playback → rewind
        audioFile.seek(44);   // skip WAV header again
    }
}
