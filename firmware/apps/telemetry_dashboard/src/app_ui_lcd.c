#include "app_ui_lcd.h"
#include "stm32746g_discovery_lcd.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#define APP_UI_LCD_LAYER 0U
#define APP_UI_LINE_BYTES 48U

static void display_line(uint16_t line, const char *format, ...);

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
    BSP_LCD_SetTextColor(LCD_COLOR_BLACK);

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

static void display_line(uint16_t line, const char *format, ...)
{
    char text[APP_UI_LINE_BYTES];
    va_list args;

    va_start(args, format);
    (void)vsnprintf(text, sizeof(text), format, args);
    va_end(args);

    BSP_LCD_ClearStringLine(line);
    BSP_LCD_DisplayStringAtLine(line, (uint8_t *)text);
}
