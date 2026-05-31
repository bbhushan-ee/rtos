#include "bsp.h"
#include <stdarg.h>
#include <stdio.h>
#include "stm32f7xx_hal.h"

#define BSP_LED1_GPIO_PORT      GPIOI
#define BSP_LED1_GPIO_CLK_EN()  __HAL_RCC_GPIOI_CLK_ENABLE()
#define BSP_LED1_PIN            GPIO_PIN_1

#define BSP_BUTTON_GPIO_PORT    GPIOI
#define BSP_BUTTON_GPIO_CLK_EN() __HAL_RCC_GPIOI_CLK_ENABLE()
#define BSP_BUTTON_PIN          GPIO_PIN_11
#define BSP_BUTTON_EXTI_IRQn    EXTI15_10_IRQn

#define BSP_ADC_TIMEOUT_MS      10U
#define BSP_TEMP_CAL1_C         30
#define BSP_TEMP_CAL2_C         110
#define BSP_TEMP_SCALE          100

#define BSP_LOG_UART                    USART1
#define BSP_LOG_UART_CLK_EN()           __HAL_RCC_USART1_CLK_ENABLE()
#define BSP_LOG_TX_GPIO_PORT            GPIOA
#define BSP_LOG_TX_GPIO_CLK_EN()        __HAL_RCC_GPIOA_CLK_ENABLE()
#define BSP_LOG_TX_PIN                  GPIO_PIN_9
#define BSP_LOG_RX_GPIO_PORT            GPIOB
#define BSP_LOG_RX_GPIO_CLK_EN()        __HAL_RCC_GPIOB_CLK_ENABLE()
#define BSP_LOG_RX_PIN                  GPIO_PIN_7
#define BSP_LOG_GPIO_AF                 GPIO_AF7_USART1
#define BSP_LOG_UART_IRQn               USART1_IRQn
#define BSP_LOG_TIMEOUT_MS              100U
#define BSP_LOG_PRINTF_BUFFER_BYTES     160U

static ADC_HandleTypeDef temperature_adc;
static UART_HandleTypeDef log_uart;
static uint8_t log_uart_rx_byte;
static bool temperature_sensor_ready;
static bool log_uart_ready;

static bool temperature_sensor_configure_channel(void);

void bsp_board_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    BSP_LED1_GPIO_CLK_EN();
    BSP_BUTTON_GPIO_CLK_EN();

    gpio.Pin = BSP_BUTTON_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BSP_BUTTON_GPIO_PORT, &gpio);
}

void bsp_led_init(bsp_led_t led)
{
    GPIO_InitTypeDef gpio = {0};

    if (led != BSP_LED1) {
        return;
    }

    gpio.Pin = BSP_LED1_PIN;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BSP_LED1_GPIO_PORT, &gpio);

    bsp_led_off(led);
}

void bsp_led_on(bsp_led_t led)
{
    if (led == BSP_LED1) {
        HAL_GPIO_WritePin(BSP_LED1_GPIO_PORT, BSP_LED1_PIN, GPIO_PIN_SET);
    }
}

void bsp_led_off(bsp_led_t led)
{
    if (led == BSP_LED1) {
        HAL_GPIO_WritePin(BSP_LED1_GPIO_PORT, BSP_LED1_PIN, GPIO_PIN_RESET);
    }
}

void bsp_led_toggle(bsp_led_t led)
{
    if (led == BSP_LED1) {
        HAL_GPIO_TogglePin(BSP_LED1_GPIO_PORT, BSP_LED1_PIN);
    }
}

bool bsp_user_button_is_pressed(void)
{
    return HAL_GPIO_ReadPin(BSP_BUTTON_GPIO_PORT, BSP_BUTTON_PIN) == GPIO_PIN_SET;
}

void bsp_user_button_exti_init(uint32_t preempt_priority)
{
    GPIO_InitTypeDef gpio = {0};

    BSP_BUTTON_GPIO_CLK_EN();

    gpio.Pin = BSP_BUTTON_PIN;
    gpio.Mode = GPIO_MODE_IT_RISING;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BSP_BUTTON_GPIO_PORT, &gpio);

    HAL_NVIC_SetPriority(BSP_BUTTON_EXTI_IRQn, preempt_priority, 0U);
    HAL_NVIC_EnableIRQ(BSP_BUTTON_EXTI_IRQn);
}

void bsp_user_button_exti_irq_handler(void)
{
    HAL_GPIO_EXTI_IRQHandler(BSP_BUTTON_PIN);
}

bool bsp_user_button_exti_pin_matches(uint16_t gpio_pin)
{
    return gpio_pin == BSP_BUTTON_PIN;
}

bool bsp_temperature_sensor_init(void)
{
    __HAL_RCC_ADC1_CLK_ENABLE();

    temperature_adc.Instance = ADC1;
    temperature_adc.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    temperature_adc.Init.Resolution = ADC_RESOLUTION_12B;
    temperature_adc.Init.ScanConvMode = DISABLE;
    temperature_adc.Init.ContinuousConvMode = DISABLE;
    temperature_adc.Init.DiscontinuousConvMode = DISABLE;
    temperature_adc.Init.NbrOfDiscConversion = 0;
    temperature_adc.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    temperature_adc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    temperature_adc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    temperature_adc.Init.NbrOfConversion = 1;
    temperature_adc.Init.DMAContinuousRequests = DISABLE;
    temperature_adc.Init.EOCSelection = ADC_EOC_SINGLE_CONV;

    if (HAL_ADC_Init(&temperature_adc) != HAL_OK) {
        temperature_sensor_ready = false;
        return false;
    }

    temperature_sensor_ready = temperature_sensor_configure_channel();
    return temperature_sensor_ready;
}

bool bsp_temperature_sensor_read_raw(uint16_t *raw)
{
    uint32_t adc_value;

    if ((raw == NULL) || !temperature_sensor_ready) {
        return false;
    }

    if (HAL_ADC_Start(&temperature_adc) != HAL_OK) {
        return false;
    }

    if (HAL_ADC_PollForConversion(&temperature_adc, BSP_ADC_TIMEOUT_MS) != HAL_OK) {
        (void)HAL_ADC_Stop(&temperature_adc);
        return false;
    }

    adc_value = HAL_ADC_GetValue(&temperature_adc);
    (void)HAL_ADC_Stop(&temperature_adc);

    *raw = (uint16_t)adc_value;
    return true;
}

bool bsp_temperature_sensor_read_centi_c(int32_t *temperature_centi_c)
{
    uint16_t raw;
    int32_t cal1;
    int32_t cal2;
    int32_t numerator;
    int32_t denominator;

    if (temperature_centi_c == NULL) {
        return false;
    }

    if (!bsp_temperature_sensor_read_raw(&raw)) {
        return false;
    }

    cal1 = (int32_t)(*TEMPSENSOR_CAL1_ADDR_CMSIS);
    cal2 = (int32_t)(*TEMPSENSOR_CAL2_ADDR_CMSIS);
    denominator = cal2 - cal1;

    if (denominator == 0) {
        return false;
    }

    numerator = ((int32_t)raw - cal1) *
                (BSP_TEMP_CAL2_C - BSP_TEMP_CAL1_C) *
                BSP_TEMP_SCALE;

    *temperature_centi_c = (numerator / denominator) +
                           (BSP_TEMP_CAL1_C * BSP_TEMP_SCALE);
    return true;
}

bool bsp_log_init(uint32_t baudrate)
{
    GPIO_InitTypeDef gpio = {0};

    BSP_LOG_UART_CLK_EN();
    BSP_LOG_TX_GPIO_CLK_EN();
    BSP_LOG_RX_GPIO_CLK_EN();

    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = BSP_LOG_GPIO_AF;

    gpio.Pin = BSP_LOG_TX_PIN;
    HAL_GPIO_Init(BSP_LOG_TX_GPIO_PORT, &gpio);

    gpio.Pin = BSP_LOG_RX_PIN;
    HAL_GPIO_Init(BSP_LOG_RX_GPIO_PORT, &gpio);

    log_uart.Instance = BSP_LOG_UART;
    log_uart.Init.BaudRate = baudrate;
    log_uart.Init.WordLength = UART_WORDLENGTH_8B;
    log_uart.Init.StopBits = UART_STOPBITS_1;
    log_uart.Init.Parity = UART_PARITY_NONE;
    log_uart.Init.Mode = UART_MODE_TX_RX;
    log_uart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    log_uart.Init.OverSampling = UART_OVERSAMPLING_16;

    log_uart_ready = HAL_UART_Init(&log_uart) == HAL_OK;
    return log_uart_ready;
}

bool bsp_log_write(const uint8_t *data, uint16_t length)
{
    if ((data == NULL) || (length == 0U) || !log_uart_ready) {
        return false;
    }

    return HAL_UART_Transmit(&log_uart,
                             (uint8_t *)data,
                             length,
                             BSP_LOG_TIMEOUT_MS) == HAL_OK;
}

bool bsp_log_rx_interrupt_init(uint32_t preempt_priority)
{
    if (!log_uart_ready) {
        return false;
    }

    HAL_NVIC_SetPriority(BSP_LOG_UART_IRQn, preempt_priority, 0U);
    HAL_NVIC_EnableIRQ(BSP_LOG_UART_IRQn);

    return HAL_UART_Receive_IT(&log_uart, &log_uart_rx_byte, 1U) == HAL_OK;
}

void bsp_log_uart_irq_handler(void)
{
    HAL_UART_IRQHandler(&log_uart);
}

__weak void bsp_log_rx_byte_callback(uint8_t byte)
{
    (void)byte;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *uart)
{
    if (uart == &log_uart) {
        bsp_log_rx_byte_callback(log_uart_rx_byte);
        (void)HAL_UART_Receive_IT(&log_uart, &log_uart_rx_byte, 1U);
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *uart)
{
    if (uart == &log_uart) {
        (void)HAL_UART_Receive_IT(&log_uart, &log_uart_rx_byte, 1U);
    }
}

int bsp_log_printf(const char *format, ...)
{
    char buffer[BSP_LOG_PRINTF_BUFFER_BYTES];
    va_list args;
    int length;

    if ((format == NULL) || !log_uart_ready) {
        return -1;
    }

    va_start(args, format);
    length = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    if (length < 0) {
        return length;
    }

    if ((uint32_t)length >= sizeof(buffer)) {
        length = (int)sizeof(buffer) - 1;
    }

    if (!bsp_log_write((const uint8_t *)buffer, (uint16_t)length)) {
        return -1;
    }

    return length;
}

static bool temperature_sensor_configure_channel(void)
{
    ADC_ChannelConfTypeDef channel = {0};

    channel.Channel = ADC_CHANNEL_TEMPSENSOR;
    channel.Rank = 1;
    channel.SamplingTime = ADC_SAMPLETIME_480CYCLES;
    channel.Offset = 0;

    return HAL_ADC_ConfigChannel(&temperature_adc, &channel) == HAL_OK;
}
