#ifndef APP_MESSAGES_H
#define APP_MESSAGES_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t sequence;
    uint32_t tick_count;
    int32_t value;
} sensor_sample_t;

typedef enum {
    INPUT_EVENT_BUTTON_PRESS = 0,
    INPUT_EVENT_TOUCH_PRESS,
} input_event_type_t;

typedef struct {
    input_event_type_t type;
    uint32_t sequence;
    uint32_t tick_count;
    uint16_t x;
    uint16_t y;
} input_event_t;

typedef enum {
    APP_COMMAND_TOGGLE_REPORTING = 0,
    APP_COMMAND_START_REPORTING,
    APP_COMMAND_STOP_REPORTING,
    APP_COMMAND_SET_REPORT_PERIOD_MS,
} app_command_type_t;

typedef enum {
    APP_COMMAND_SOURCE_BUTTON = 0,
    APP_COMMAND_SOURCE_TOUCH,
    APP_COMMAND_SOURCE_CLI,
} app_command_source_t;

typedef struct {
    app_command_type_t type;
    app_command_source_t source;
    uint32_t sequence;
    uint32_t value;
} app_command_t;

typedef struct {
    uint32_t sequence;
    uint32_t tick_count;
    uint32_t sample_count;
    int32_t average_temperature_centi_c;
    int32_t min_temperature_centi_c;
    int32_t max_temperature_centi_c;
    bool reporting_enabled;
    uint32_t report_period_ms;
} ui_model_t;

#endif
