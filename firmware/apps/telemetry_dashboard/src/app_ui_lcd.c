#include "app_ui_lcd.h"
#include "stm32746g_discovery_lcd.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define APP_UI_LCD_LAYER 0U
#define APP_UI_LINE_BYTES 48U
#define APP_UI_LINE_CHARACTERS 30U
#define APP_UI_BUTTON_Y 232U
#define APP_UI_BUTTON_WIDTH 160U
#define APP_UI_BUTTON_HEIGHT 40U
#define APP_UI_START_BUTTON_X 40U
#define APP_UI_STOP_BUTTON_X 280U

static void display_line(uint16_t line, const char *format, ...);
static void draw_button(uint16_t x, uint32_t color, const char *label);

bool app_ui_lcd_init(void)
{
    if (BSP_LCD_Init() != LCD_OK) {
        return false;
    }

    BSP_LCD_LayerDefaultInit(APP_UI_LCD_LAYER, LCD_FB_START_ADDRESS);
    BSP_LCD_SelectLayer(APP_UI_LCD_LAYER);
    BSP_LCD_DisplayOn();
    BSP_LCD_Clear(LCD_COLOR_WHITE);
    BSP_LCD_SetBackColor(LCD_COLOR_WHITE);
    BSP_LCD_SetTextColor(LCD_COLOR_DARKBLUE);
    BSP_LCD_DisplayStringAtLine(0U, (uint8_t *)"Telemetry Dashboard");
    draw_button(APP_UI_START_BUTTON_X, LCD_COLOR_DARKGREEN, "START");
    draw_button(APP_UI_STOP_BUTTON_X, LCD_COLOR_DARKRED, "STOP");

    return true;
}

void app_ui_lcd_render(const ui_model_t *model)
{
    if (model == NULL) {
        return;
    }

    BSP_LCD_SetTextColor(LCD_COLOR_BLACK);
    display_line(2U,
                 "Average: %ld.%02ld C",
                 (long)(model->average_temperature_centi_c / 100),
                 labs((long)(model->average_temperature_centi_c % 100)));
    display_line(3U,
                 "Minimum: %ld.%02ld C",
                 (long)(model->min_temperature_centi_c / 100),
                 labs((long)(model->min_temperature_centi_c % 100)));
    display_line(4U,
                 "Maximum: %ld.%02ld C",
                 (long)(model->max_temperature_centi_c / 100),
                 labs((long)(model->max_temperature_centi_c % 100)));
    display_line(5U, "Samples: %lu", (unsigned long)model->sample_count);
    display_line(6U,
                 "UART rate: %lu ms",
                 (unsigned long)model->report_period_ms);

    BSP_LCD_SetTextColor(model->reporting_enabled ? LCD_COLOR_DARKGREEN
                                                  : LCD_COLOR_RED);
    display_line(8U,
                 "UART reporting: %s",
                 model->reporting_enabled ? "ON" : "OFF");
}

bool app_ui_lcd_touch_command(uint16_t x,
                              uint16_t y,
                              app_command_type_t *command_type)
{
    if ((command_type == NULL) ||
        (y < APP_UI_BUTTON_Y) ||
        (y >= (APP_UI_BUTTON_Y + APP_UI_BUTTON_HEIGHT))) {
        return false;
    }

    if ((x >= APP_UI_START_BUTTON_X) &&
        (x < (APP_UI_START_BUTTON_X + APP_UI_BUTTON_WIDTH))) {
        *command_type = APP_COMMAND_START_REPORTING;
        return true;
    }

    if ((x >= APP_UI_STOP_BUTTON_X) &&
        (x < (APP_UI_STOP_BUTTON_X + APP_UI_BUTTON_WIDTH))) {
        *command_type = APP_COMMAND_STOP_REPORTING;
        return true;
    }

    return false;
}

static void display_line(uint16_t line, const char *format, ...)
{
    char text[APP_UI_LINE_BYTES];
    size_t length;
    va_list args;

    va_start(args, format);
    (void)vsnprintf(text, sizeof(text), format, args);
    va_end(args);

    length = strlen(text);
    while ((length < APP_UI_LINE_CHARACTERS) &&
           (length < (sizeof(text) - 1U))) {
        text[length] = ' ';
        length++;
    }
    text[length] = '\0';

    BSP_LCD_DisplayStringAtLine(line, (uint8_t *)text);
}

static void draw_button(uint16_t x, uint32_t color, const char *label)
{
    uint16_t label_width =
        (uint16_t)(strlen(label) * BSP_LCD_GetFont()->Width);

    BSP_LCD_SetTextColor(color);
    BSP_LCD_FillRect(x,
                     APP_UI_BUTTON_Y,
                     APP_UI_BUTTON_WIDTH,
                     APP_UI_BUTTON_HEIGHT);
    BSP_LCD_SetBackColor(color);
    BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
    BSP_LCD_DisplayStringAt(x + ((APP_UI_BUTTON_WIDTH - label_width) / 2U),
                            APP_UI_BUTTON_Y + 8U,
                            (uint8_t *)label,
                            LEFT_MODE);
    BSP_LCD_SetBackColor(LCD_COLOR_WHITE);
}
