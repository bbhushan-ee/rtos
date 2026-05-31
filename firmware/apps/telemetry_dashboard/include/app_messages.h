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
} input_event_type_t;

typedef struct {
    input_event_type_t type;
    uint32_t sequence;
    uint32_t tick_count;
} input_event_t;

typedef struct {
    bool reporting_enabled;
    uint32_t sequence;
} telemetry_control_t;

#endif
