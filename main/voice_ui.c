/*
 * 语音交互UI实现 - 简化版
 */

#include "voice_ui.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "VoiceUI";

static lv_obj_t *voice_screen = NULL;
static lv_obj_t *text_label = NULL;

void voice_ui_create(void)
{
    ESP_LOGI(TAG, "Creating voice UI");

    voice_screen = lv_obj_create(NULL);
    lv_obj_set_size(voice_screen, 360, 360);
    lv_obj_set_style_bg_color(voice_screen, lv_color_hex(0x1a1a2e), 0);

    lv_obj_t *title = lv_label_create(voice_screen);
    lv_label_set_text(title, "Voice Assistant");
    lv_obj_set_style_text_color(title, lv_color_hex(0xD4AF37), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 15);

    text_label = lv_label_create(voice_screen);
    lv_label_set_text(text_label, "Hello! How can I help you?");
    lv_obj_set_style_text_color(text_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(text_label, &lv_font_montserrat_14, 0);
    lv_obj_align(text_label, LV_ALIGN_CENTER, 0, 0);

    ESP_LOGI(TAG, "Voice UI created");
}

void voice_ui_show(void)
{
    if (voice_screen) {
        lv_scr_load(voice_screen);
    }
}

void voice_ui_set_text(const char *text)
{
    if (text_label && text) {
        lv_label_set_text(text_label, text);
    }
}
