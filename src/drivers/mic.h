#ifndef MIC_H
#define MIC_H

#include <Arduino.h>
#include "interfaces/mic_interface.h"
#include <driver/i2s.h>
#include "../config.h"

class Mic : public IMic {
private:
    i2s_port_t i2s_num = I2S_NUM_0;
    int bck_pin = MIC_I2S_BCK_PIN;       // SCK
    int ws_pin = MIC_I2S_WS_PIN;        // WS
    int data_out_pin = MIC_I2S_SD_PIN;  // SD
    uint32_t sample_rate;

public:
    explicit Mic(uint32_t rate = 16000) : sample_rate(rate) {}

    void init() override {
        // I2S Configuration for ESP32 and INMP441 Microphone
        i2s_config_t i2s_config = {
            .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
            .sample_rate = sample_rate,
            .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
            .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
            .communication_format = I2S_COMM_FORMAT_STAND_I2S,
            .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
            .dma_buf_count = 8,
            .dma_buf_len = 256,
            .use_apll = false,
            .tx_desc_auto_clear = false,
            .fixed_mclk = 0
        };

        // I2S Pin Configuration
        i2s_pin_config_t pin_config = {
            .bck_io_num = bck_pin,
            .ws_io_num = ws_pin,
            .data_out_num = -1, // Not used for mic
            .data_in_num = data_out_pin
        };

        // Install and configure the I2S driver
        i2s_driver_install(i2s_num, &i2s_config, 0, NULL);
        i2s_set_pin(i2s_num, &pin_config);
        i2s_zero_dma_buffer(i2s_num);
    }

    int readSample() override {
        int16_t sample = 0;
        size_t bytes_read;
        i2s_read(i2s_num, &sample, sizeof(sample), &bytes_read, portMAX_DELAY);
        return sample;
    }

    // A batch-read function is important for fast continuous recording
    size_t readChunk(char* buffer, size_t size) {
        size_t bytes_read = 0;
        i2s_read(i2s_num, buffer, size, &bytes_read, portMAX_DELAY);
        return bytes_read;
    }
};

#endif // MIC_H