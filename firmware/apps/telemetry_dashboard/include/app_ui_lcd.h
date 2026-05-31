#ifndef APP_UI_LCD_H
#define APP_UI_LCD_H

#include "app_messages.h"
#include <stdbool.h>
#include <stdint.h>

bool app_ui_lcd_init(void);
void app_ui_lcd_render(const ui_model_t *model);
bool app_ui_lcd_touch_command(uint16_t x,
                              uint16_t y,
                              app_command_type_t *command_type);

#endif
