#ifndef LV_PORT_H
#define LV_PORT_H

#include "lvgl.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

void lv_port_disp_init(void);
void lv_port_indev_init(void);
void lv_tick_task(void *arg);
esp_err_t lv_port_disp_read_framebuffer(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint8_t *buffer);

#ifdef __cplusplus
}
#endif

#endif /* LV_PORT_H */