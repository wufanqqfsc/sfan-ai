/*
 * 音频驱动实现 - I2S接口
 */

#include "audio.h"
#include "esp_log.h"
#include "driver/i2s.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "AudioDriver";

#define I2S_NUM I2S_NUM_0

#define I2S_LRCK_PIN 33
#define I2S_BCLK_PIN 32
#define I2S_DOUT_PIN 35
#define I2S_DIN_PIN 34
#define I2S_MCLK_PIN 2
#define AMP_EN_PIN 4

static audio_callback_t g_callback = NULL;
static void *g_callback_arg = NULL;

static void audio_rx_task(void *arg) {
    size_t bytes_read = 0;
    uint8_t buffer[512];

    while (1) {
        i2s_read(I2S_NUM, buffer, sizeof(buffer), &bytes_read, portMAX_DELAY);
        if (g_callback && bytes_read > 0) {
            g_callback(buffer, bytes_read, g_callback_arg);
        }
    }
}

esp_err_t audio_init(void) {
    ESP_LOGI(TAG, "Initializing audio driver");

    gpio_config_t amp_cfg = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << AMP_EN_PIN,
    };
    gpio_config(&amp_cfg);
    gpio_set_level(AMP_EN_PIN, 1);
    ESP_LOGI(TAG, "Amplifier enabled");

    i2s_config_t i2s_config = {
        .mode = I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX,
        .sample_rate = AUDIO_SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 8,
        .dma_buf_len = 64,
        .use_apll = false,
    };

    ESP_ERROR_CHECK(i2s_driver_install(I2S_NUM, &i2s_config, 0, NULL));

    i2s_pin_config_t pin_config = {
        .mck_io_num = I2S_MCLK_PIN,
        .bck_io_num = I2S_BCLK_PIN,
        .ws_io_num = I2S_LRCK_PIN,
        .data_out_num = I2S_DOUT_PIN,
        .data_in_num = I2S_DIN_PIN,
    };

    ESP_ERROR_CHECK(i2s_set_pin(I2S_NUM, &pin_config));

    ESP_LOGI(TAG, "Audio driver initialized");
    return ESP_OK;
}

esp_err_t audio_start_recording(audio_callback_t callback, void *arg) {
    if (!callback) return ESP_ERR_INVALID_ARG;

    g_callback = callback;
    g_callback_arg = arg;

    xTaskCreate(audio_rx_task, "audio_rx_task", 4096, NULL, 5, NULL);
    ESP_LOGI(TAG, "Recording started");

    return ESP_OK;
}

esp_err_t audio_stop_recording(void) {
    g_callback = NULL;
    g_callback_arg = NULL;
    ESP_LOGI(TAG, "Recording stopped");
    return ESP_OK;
}

esp_err_t audio_play(const uint8_t *data, size_t len) {
    if (!data || len == 0) return ESP_ERR_INVALID_ARG;

    size_t bytes_written = 0;
    esp_err_t ret = i2s_write(I2S_NUM, data, len, &bytes_written, portMAX_DELAY);

    if (ret == ESP_OK && bytes_written != len) {
        ESP_LOGW(TAG, "Only wrote %zu of %zu bytes", bytes_written, len);
    }

    return ret;
}

esp_err_t audio_set_volume(uint8_t volume) {
    ESP_LOGI(TAG, "Volume set to %d%%", volume);
    return ESP_OK;
}

