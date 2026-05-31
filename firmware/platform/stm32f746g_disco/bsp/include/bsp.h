#ifndef BSP_H
#define BSP_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    BSP_LED1 = 0,
} bsp_led_t;

void bsp_board_init(void);
void bsp_led_init(bsp_led_t led);
void bsp_led_on(bsp_led_t led);
void bsp_led_off(bsp_led_t led);
void bsp_led_toggle(bsp_led_t led);
bool bsp_user_button_is_pressed(void);
void bsp_user_button_exti_init(uint32_t preempt_priority);
void bsp_user_button_exti_irq_handler(void);
bool bsp_user_button_exti_pin_matches(uint16_t gpio_pin);
bool bsp_temperature_sensor_init(void);
bool bsp_temperature_sensor_read_raw(uint16_t *raw);
bool bsp_temperature_sensor_read_centi_c(int32_t *temperature_centi_c);
bool bsp_log_init(uint32_t baudrate);
bool bsp_log_write(const uint8_t *data, uint16_t length);
bool bsp_log_rx_interrupt_init(uint32_t preempt_priority);
void bsp_log_uart_irq_handler(void);
void bsp_log_rx_byte_callback(uint8_t byte);
int bsp_log_printf(const char *format, ...);

#endif
