#ifndef _VOICE_UI_H_
#define _VOICE_UI_H_

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

void voice_ui_create(void);
void voice_ui_show(void);
void voice_ui_set_text(const char *text);

#ifdef __cplusplus
}
#endif

#endif
