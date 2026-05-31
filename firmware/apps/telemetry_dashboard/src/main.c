#include "FreeRTOS.h"
#include "app_tasks.h"
#include "bsp.h"
#include "stm32f7xx_hal.h"
#include "task.h"

static void system_clock_config(void);

int main(void)
{
    HAL_Init();
    system_clock_config();
    bsp_board_init();
    bsp_led_init(BSP_LED1);

    app_tasks_create();

    vTaskStartScheduler();

    configASSERT(0);

    for (;;) {
    }
}

static void system_clock_config(void)
{
    /*
     * Stay on reset HSI for the early product skeleton. Move to HSE/PLL only
     * when a later BSP exercise needs accurate peripheral clocks.
     */
    SystemCoreClockUpdate();
}
