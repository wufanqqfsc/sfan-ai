/*
 * 音频驱动头文件 - I2S接口
 */

#ifndef _AUDIO_DRIVER_H_
#define _AUDIO_DRIVER_H_

#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define AUDIO_SAMPLE_RATE 16000
#define AUDIO_CHANNELS 1
#define AUDIO_BITS_PER_SAMPLE 16

typedef void (*audio_callback_t)(const uint8_t *data, size_t len, void *arg);

esp_err_t audio_init(void);
esp_err_t audio_start_recording(audio_callback_t callback, void *arg);
esp_err_t audio_stop_recording(void);
esp_err_t audio_play(const uint8_t *data, size_t len);
esp_err_t audio_set_volume(uint8_t volume);

#ifdef __cplusplus
}
#endif

#endif

