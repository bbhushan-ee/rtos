#include "FreeRTOS.h"
#include "bsp.h"
#include "stm32f7xx_hal.h"
#include "task.h"

extern void xPortSysTickHandler(void);

void NMI_Handler(void)
{
    for (;;) {
    }
}

void HardFault_Handler(void)
{
    for (;;) {
    }
}

void MemManage_Handler(void)
{
    for (;;) {
    }
}

void BusFault_Handler(void)
{
    for (;;) {
    }
}

void UsageFault_Handler(void)
{
    for (;;) {
    }
}

void DebugMon_Handler(void)
{
}

void SysTick_Handler(void)
{
    HAL_IncTick();

    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        xPortSysTickHandler();
    }
}

void EXTI15_10_IRQHandler(void)
{
    bsp_user_button_exti_irq_handler();
}

void USART1_IRQHandler(void)
{
    bsp_log_uart_irq_handler();
}
