#ifndef APP_UI_LCD_H
#define APP_UI_LCD_H

#include "app_messages.h"
#include <stdbool.h>

bool app_ui_lcd_init(void);
void app_ui_lcd_render(const ui_model_t *model);

#endif
