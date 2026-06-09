/*
 * ESP32-S3 AI 风水罗盘 - 主程序
 *
 * 使用 lv_timer_pause/resume 来控制显示刷新，避免在无 UI 对象时触发崩溃
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "driver/uart.h"
#include "lvgl.h"

#include "lv_port.h"
#include "compass_ui.h"
#include "voice_ui.h"

static const char *TAG = "sfan_ai";

static volatile int g_screen = 0;
static compass_ui_t *g_compass = NULL;
static float g_angle = 0.0f;
static bool g_demo_on = true;
static lv_disp_t *g_disp = NULL;

static void demo_task(void *arg)
{
    ESP_LOGI(TAG, "Demo angle task (IMU not active)");
    while (1) {
        if (g_demo_on) {
            g_angle += 0.5f;
            if (g_angle >= 360.0f) g_angle -= 360.0f;
            if (g_screen == 0 && g_compass) {
                compass_ui_update_angle(g_angle);
                /* 刷新显示 */
                if (g_disp && g_disp->refr_timer) {
                    lv_timer_resume(g_disp->refr_timer);
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

static void console_task(void *arg)
{
    uint8_t buf[64];
    while (1) {
        int len = uart_read_bytes(UART_NUM_0, buf, sizeof(buf) - 1, pdMS_TO_TICKS(100));
        if (len > 0) {
            buf[len] = '\0';
            char *s = (char *)buf;
            for (int i = 0; i < len; i++) {
                if (s[i] == '\r' || s[i] == '\n') s[i] = '\0';
            }
            if (strstr(s, "v") || strstr(s, "V")) {
                if (g_screen == 0) {
                    ESP_LOGI(TAG, "Switching -> voice UI");
                    voice_ui_show();
                    g_screen = 1;
                } else {
                    ESP_LOGI(TAG, "Switching -> compass UI");
                    if (g_compass) lv_scr_load(g_compass->screen);
                    g_screen = 0;
                }
                /* 刷新显示 */
                if (g_disp && g_disp->refr_timer) {
                    lv_timer_resume(g_disp->refr_timer);
                }
            } else if (strstr(s, "demo")) {
                g_demo_on = !g_demo_on;
                ESP_LOGI(TAG, "Demo: %s", g_demo_on ? "ON" : "OFF");
            } else if (strstr(s, "help")) {
                printf("Commands: v=switch UI | demo=toggle | help\n");
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "===========================================");
    ESP_LOGI(TAG, "  ESP32-S3 AI FengShui Compass");
    ESP_LOGI(TAG, "  Built: %s %s", __DATE__, __TIME__);
    ESP_LOGI(TAG, "===========================================");

    lv_init();
    lv_port_disp_init();

    g_disp = lv_disp_get_default();
    if (g_disp && g_disp->refr_timer) {
        lv_timer_pause(g_disp->refr_timer);
    }

    xTaskCreate(lv_tick_task, "lv_tick", 2048, NULL, 10, NULL);
    ESP_LOGI(TAG, "Display + LVGL ready");

    compass_ui_create();
    g_compass = compass_ui_get();
    lv_scr_load(g_compass->screen);
    voice_ui_create();
    ESP_LOGI(TAG, "Compass UI and Voice UI created");

    xTaskCreate(demo_task, "demo", 2048, NULL, 5, NULL);
    xTaskCreate(console_task, "console", 4096, NULL, 3, NULL);

    ESP_LOGI(TAG, "System ready! 'v'=switch UI | 'demo'=toggle");

    /* 立即刷新一次显示 */
    if (g_disp && g_disp->refr_timer) {
        lv_timer_resume(g_disp->refr_timer);
    }

    while (1) {
        lv_task_handler();
        /* 暂停计时器以避免连续刷新导致的崩溃 */
        if (g_disp && g_disp->refr_timer) {
            lv_timer_pause(g_disp->refr_timer);
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
