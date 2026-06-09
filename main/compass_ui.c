/*
 * 罗盘UI - 使用 LVGL 基础对象
 */

#include "compass_ui.h"
#include "esp_log.h"
#include "lvgl.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

static const char *TAG = "CompassUI";

static compass_ui_t g_compass = {0};

static const char *bagua_py[]  = {"Kan","Gen","Zhen","Xun","Li","Kun","Dui","Qian"};
static const char *wuxing_cn[] = {"水","土","木","木","火","土","金","金"};
static const char *dir_cn[]    = {"北","东北","东","东南","南","西南","西","西北"};

void compass_ui_create(void)
{
    ESP_LOGI(TAG, "Creating compass UI");

    compass_ui_t *ui = &g_compass;
    ui->current_angle = 0.0f;

    /* 背景 */
    ui->screen = lv_obj_create(NULL);
    lv_obj_set_size(ui->screen, 360, 360);
    lv_obj_set_style_bg_color(ui->screen, lv_color_hex(0x0D0D1A), 0);

    /* 标题 */
    lv_obj_t *title = lv_label_create(ui->screen);
    lv_label_set_text(title, "AI FengShui Compass");
    lv_obj_set_style_text_color(title, lv_color_hex(0xD4AF37), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_14, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);

    /* 主角度标签 */
    ui->angle_label = lv_label_create(ui->screen);
    lv_label_set_text(ui->angle_label, "0°");
    lv_obj_set_style_text_color(ui->angle_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(ui->angle_label, &lv_font_montserrat_28, 0);
    lv_obj_align(ui->angle_label, LV_ALIGN_CENTER, 0, -20);

    /* 方向标签 */
    ui->direction_label = lv_label_create(ui->screen);
    lv_label_set_text(ui->direction_label, "北");
    lv_obj_set_style_text_color(ui->direction_label, lv_color_hex(0xD4AF37), 0);
    lv_obj_set_style_text_font(ui->direction_label, &lv_font_montserrat_32, 0);
    lv_obj_align(ui->direction_label, LV_ALIGN_CENTER, 0, 20);

    /* 八卦标签 */
    ui->bagua_label = lv_label_create(ui->screen);
    lv_label_set_text(ui->bagua_label, "Kan 水");
    lv_obj_set_style_text_color(ui->bagua_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_style_text_font(ui->bagua_label, &lv_font_montserrat_16, 0);
    lv_obj_align(ui->bagua_label, LV_ALIGN_CENTER, 0, 60);

    ESP_LOGI(TAG, "Compass UI created");
}

void compass_ui_update_angle(float angle)
{
    compass_ui_t *ui = &g_compass;
    if (!ui->screen) return;

    float na = fmodf(angle, 360.0f);
    if (na < 0) na += 360.0f;
    ui->current_angle = na;

    int dir_idx = ((int)((na + 22.5f) / 45.0f)) % 8;
    static char buf[48];

    snprintf(buf, sizeof(buf), "%.0f°", na);
    lv_label_set_text(ui->angle_label, buf);

    snprintf(buf, sizeof(buf), "%s", dir_cn[dir_idx]);
    lv_label_set_text(ui->direction_label, buf);

    snprintf(buf, sizeof(buf), "%s %s", bagua_py[dir_idx], wuxing_cn[dir_idx]);
    lv_label_set_text(ui->bagua_label, buf);
}

compass_ui_t *compass_ui_get(void)
{
    return &g_compass;
}
