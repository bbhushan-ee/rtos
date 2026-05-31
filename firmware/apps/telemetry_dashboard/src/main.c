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
    RCC_ClkInitTypeDef clocks = {0};
    RCC_OscInitTypeDef oscillator = {0};

    oscillator.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    oscillator.HSEState = RCC_HSE_ON;
    oscillator.PLL.PLLState = RCC_PLL_ON;
    oscillator.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    oscillator.PLL.PLLM = 25U;
    oscillator.PLL.PLLN = 400U;
    oscillator.PLL.PLLP = RCC_PLLP_DIV2;
    oscillator.PLL.PLLQ = 8U;
    configASSERT(HAL_RCC_OscConfig(&oscillator) == HAL_OK);

    configASSERT(HAL_PWREx_EnableOverDrive() == HAL_OK);

    clocks.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                       RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clocks.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clocks.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clocks.APB1CLKDivider = RCC_HCLK_DIV4;
    clocks.APB2CLKDivider = RCC_HCLK_DIV2;
    configASSERT(HAL_RCC_ClockConfig(&clocks, FLASH_LATENCY_6) == HAL_OK);
}
