#include "app_touch.h"
#include "stm32746g_discovery_ts.h"

#include <stddef.h>

#define APP_TOUCH_WIDTH  480U
#define APP_TOUCH_HEIGHT 272U

bool app_touch_init(void)
{
    return BSP_TS_Init(APP_TOUCH_WIDTH, APP_TOUCH_HEIGHT) == TS_OK;
}

bool app_touch_read(uint16_t *x, uint16_t *y, bool *pressed)
{
    TS_StateTypeDef state = {0};

    if ((x == NULL) || (y == NULL) || (pressed == NULL)) {
        return false;
    }

    if (BSP_TS_GetState(&state) != TS_OK) {
        return false;
    }

    *pressed = state.touchDetected > 0U;
    if (*pressed) {
        *x = state.touchX[0];
        *y = state.touchY[0];
    }

    return true;
}
