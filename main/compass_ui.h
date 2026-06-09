#ifndef _COMPASS_UI_H_
#define _COMPASS_UI_H_

#include <stdint.h>
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    lv_obj_t *screen;
    lv_obj_t *canvas;
    lv_obj_t *angle_label;
    lv_obj_t *direction_label;
    lv_obj_t *bagua_label;
    float current_angle;
} compass_ui_t;

void compass_ui_create(void);
void compass_ui_update_angle(float angle);
compass_ui_t *compass_ui_get(void);

#ifdef __cplusplus
}
#endif

#endif
