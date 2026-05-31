#include "FreeRTOS.h"
#include "app_messages.h"
#include "app_tasks.h"
#include "app_touch.h"
#include "app_ui_lcd.h"
#include "bsp.h"
#include "message_buffer.h"
#include "queue.h"
#include "semphr.h"
#include "stream_buffer.h"
#include "task.h"
#include "timers.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HEARTBEAT_STACK_WORDS           256U
#define GET_TEMPERATURE_STACK_WORDS     256U
#define PROCESS_TEMPERATURE_STACK_WORDS 256U
#define PROCESS_UART_LOG_STACK_WORDS    384U
#define TASK_HEALTH_STACK_WORDS         256U
#define INPUT_STACK_WORDS               256U
#define INPUT_EVENT_STACK_WORDS         256U
#define CLI_STACK_WORDS                 384U
#define UI_STACK_WORDS                  512U
#define TOUCH_STACK_WORDS               256U

#define HEARTBEAT_PRIORITY              (tskIDLE_PRIORITY + 1U)
#define GET_TEMPERATURE_PRIORITY        (tskIDLE_PRIORITY + 1U)
#define PROCESS_TEMPERATURE_PRIORITY    (tskIDLE_PRIORITY + 1U)
#define PROCESS_UART_LOG_PRIORITY       (tskIDLE_PRIORITY + 1U)
#define STACK_HEALTH_LOG_PRIORITY       (tskIDLE_PRIORITY + 1U)
#define INPUT_PRIORITY                  (tskIDLE_PRIORITY + 2U)
#define INPUT_EVENT_PRIORITY            (tskIDLE_PRIORITY + 1U)
#define CLI_PRIORITY                    (tskIDLE_PRIORITY + 2U)
#define UI_PRIORITY                     (tskIDLE_PRIORITY + 1U)
#define TOUCH_PRIORITY                  (tskIDLE_PRIORITY + 1U)

#define TEMPERATURE_QUEUE_SIZE             10U
#define INPUT_EVENT_QUEUE_SIZE              8U
#define APP_COMMAND_QUEUE_SIZE               8U
#define UI_MODEL_QUEUE_SIZE                  1U
#define LOG_MESSAGE_BUFFER_SIZE            512U
#define LOG_MESSAGE_MAX_SIZE               160U
#define TEMPERATURE_LOG_PERIOD_MS          1000U
#define TEMPERATURE_LOG_PERIOD_MIN_MS       100U
#define TEMPERATURE_LOG_PERIOD_MAX_MS     60000U
#define BUTTON_DEBOUNCE_MS                  500U
#define CLI_RX_STREAM_BUFFER_SIZE           128U
#define CLI_RX_TRIGGER_LEVEL                  1U
#define CLI_LINE_MAX_SIZE                    64U
#define UI_REFRESH_PERIOD_MS                500U
#define TOUCH_POLL_PERIOD_MS                 50U

typedef struct
{
    int32_t DegreeCels;
} TemperatureSample_t;

static TaskHandle_t heartbeatTaskHandle;
static TaskHandle_t getTemperatureTaskHandle;
static TaskHandle_t processTemperatureTaskHandle;
static TaskHandle_t logDataOverUartHandle;
static TaskHandle_t stackHealthTaskHandle;
static TaskHandle_t inputTaskHandle;
static TaskHandle_t inputEventTaskHandle;
static TaskHandle_t cliTaskHandle;
static TaskHandle_t uiTaskHandle;
static TaskHandle_t touchTaskHandle;

static QueueHandle_t TempDegCelciusQueueHandle;
static QueueHandle_t inputEventQueueHandle;
static QueueHandle_t appCommandQueueHandle;
static QueueHandle_t uiModelQueueHandle;
static MessageBufferHandle_t logMessageBufferHandle;
static StreamBufferHandle_t cliRxStreamBufferHandle;
static SemaphoreHandle_t logMessageMutexHandle;
static TimerHandle_t buttonDebounceTimerHandle;
static volatile bool buttonDebounceOpen = true;

volatile configSTACK_DEPTH_TYPE g_heartbeat_stack_hwm;
volatile configSTACK_DEPTH_TYPE g_sensor_stack_hwm;
volatile configSTACK_DEPTH_TYPE g_processing_stack_hwm;
volatile configSTACK_DEPTH_TYPE g_log_stack_hwm;
volatile configSTACK_DEPTH_TYPE g_input_stack_hwm;
volatile configSTACK_DEPTH_TYPE g_input_event_stack_hwm;
volatile configSTACK_DEPTH_TYPE g_cli_stack_hwm;
volatile configSTACK_DEPTH_TYPE g_ui_stack_hwm;
volatile configSTACK_DEPTH_TYPE g_touch_stack_hwm;
volatile uint32_t g_button_press_count;
volatile uint32_t g_button_event_count;
volatile input_event_t g_last_input_event;
volatile bool g_telemetry_reporting_enabled = true;
volatile uint32_t g_log_message_drop_count;
volatile uint32_t g_cli_rx_byte_count;
volatile uint32_t g_cli_rx_drop_count;
volatile uint32_t g_cli_command_count;
volatile uint32_t g_cli_line_overflow_count;
volatile char g_last_cli_command[CLI_LINE_MAX_SIZE];
volatile uint32_t g_app_command_processed_count;
volatile uint32_t g_app_command_drop_count;
volatile app_command_t g_last_app_command;
volatile uint32_t g_telemetry_log_period_ms = TEMPERATURE_LOG_PERIOD_MS;
volatile ui_model_t g_ui_model;
volatile uint32_t g_ui_model_publish_count;
volatile uint32_t g_ui_model_update_count;
volatile uint32_t g_ui_model_coalesced_count;
volatile bool g_ui_lcd_ready;
volatile bool g_touch_ready;
volatile uint32_t g_touch_press_count;
volatile uint32_t g_touch_ignored_count;
volatile uint32_t g_touch_read_error_count;
volatile input_event_t g_last_touch_event;

static void heartbeat_task(void *argument);
static void app_taskQueue_create(void);
static void getTemperature_task(void *argument);
static void processTemperature(void *argument);
static void logDataOverUart(void *argument);
static void healthTask(void *argument);
static void input_task(void *argument);
static void input_event_task(void *argument);
static void cli_task(void *argument);
static void ui_task(void *argument);
static void touch_task(void *argument);
static void cli_process_command(const char *command);
static void cli_record_command(const char *command);
static bool app_command_send(const app_command_t *command);
static void app_command_apply(const app_command_t *command,
                              bool *reporting_enabled,
                              uint32_t *report_period_ms);
static void button_debounce_timer_callback(TimerHandle_t timer);
static void log_message_send(const char *message, size_t length);

void app_tasks_create(void)
{
    BaseType_t ok;

    app_taskQueue_create();

    buttonDebounceTimerHandle =
        xTimerCreate("ButtonDebounce",
                     pdMS_TO_TICKS(BUTTON_DEBOUNCE_MS),
                     pdFALSE,
                     NULL,
                     button_debounce_timer_callback);
    configASSERT(buttonDebounceTimerHandle != NULL);

    ok = xTaskCreate(heartbeat_task,
                     "Heartbeat",
                     HEARTBEAT_STACK_WORDS,
                     NULL,
                     HEARTBEAT_PRIORITY,
                     &heartbeatTaskHandle);
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(getTemperature_task,
                     "Temperature processing task",
                    GET_TEMPERATURE_STACK_WORDS,
                    NULL,
                    GET_TEMPERATURE_PRIORITY,
                    &getTemperatureTaskHandle);
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(processTemperature,
                    "Process Temperature",
                    PROCESS_TEMPERATURE_STACK_WORDS,
                    NULL,
                    PROCESS_TEMPERATURE_PRIORITY,
                    &processTemperatureTaskHandle);
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(logDataOverUart,
                         "LOG OVER UART TASK",
                         PROCESS_UART_LOG_STACK_WORDS,
                         NULL,
                         PROCESS_UART_LOG_PRIORITY,
                         &logDataOverUartHandle );
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(healthTask,
                         "Stack Health Task",
                         TASK_HEALTH_STACK_WORDS,
                         NULL,
                         STACK_HEALTH_LOG_PRIORITY,
                         &stackHealthTaskHandle );
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(input_task,
                     "Input",
                     INPUT_STACK_WORDS,
                     NULL,
                     INPUT_PRIORITY,
                     &inputTaskHandle);
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(input_event_task,
                     "InputEvent",
                     INPUT_EVENT_STACK_WORDS,
                     NULL,
                     INPUT_EVENT_PRIORITY,
                     &inputEventTaskHandle);
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(cli_task,
                     "CLI",
                     CLI_STACK_WORDS,
                     NULL,
                     CLI_PRIORITY,
                     &cliTaskHandle);
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(ui_task,
                     "UI",
                     UI_STACK_WORDS,
                     NULL,
                     UI_PRIORITY,
                     &uiTaskHandle);
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(touch_task,
                     "Touch",
                     TOUCH_STACK_WORDS,
                     NULL,
                     TOUCH_PRIORITY,
                     &touchTaskHandle);
    configASSERT(ok == pdPASS);
}

static void heartbeat_task(void *argument)
{
    TickType_t last_wake_time = xTaskGetTickCount();

    (void)argument;

    for (;;) {
        bsp_led_toggle(BSP_LED1);
        xTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(500));
    }
}

static void getTemperature_task(void *argument)
{
    TickType_t prvWakeTime;
    TemperatureSample_t prvTemperatureData;
    BaseType_t ok;

    (void)argument;

    prvWakeTime = xTaskGetTickCount();
    configASSERT(bsp_temperature_sensor_init());

    for(;;)
    {
      if(true == bsp_temperature_sensor_read_centi_c(&prvTemperatureData.DegreeCels))
      {
        /*Send sensor data to queue*/
        ok = xQueueSend(TempDegCelciusQueueHandle, (void*)&prvTemperatureData, pdMS_TO_TICKS(10));
        configASSERT(ok == pdPASS);
      }
      else
      {
        /*failed to get temperature*/
        /*Later on we will add logging data here and reason why it failed*/
        taskYIELD();
      }

      xTaskDelayUntil(&prvWakeTime, pdMS_TO_TICKS(100));
    }
}

static void processTemperature(void *argument)
{
    TemperatureSample_t prvTemperatureData_st;
    uint32_t count;
    int64_t sum;
    int32_t averageTemperature;
    int32_t minTemperature;
    int32_t maxTemperature;
    TickType_t lastSendTime;
    TickType_t now;
    app_command_t command;
    ui_model_t uiModel;
    bool reportingEnabled;
    uint32_t reportPeriodMs;
    char message[LOG_MESSAGE_MAX_SIZE];
    int length;

    (void)argument;

    count = 0;
    sum = 0;
    reportingEnabled = true;
    reportPeriodMs = TEMPERATURE_LOG_PERIOD_MS;
    lastSendTime = xTaskGetTickCount();
    minTemperature = INT32_MAX;
    maxTemperature = INT32_MIN;
    averageTemperature = 0;

    for(;;)
    {
      if( pdPASS == xQueueReceive(TempDegCelciusQueueHandle, &prvTemperatureData_st, portMAX_DELAY))
      {
        while (xQueueReceive(appCommandQueueHandle, &command, 0) == pdPASS)
        {
            app_command_apply(&command, &reportingEnabled, &reportPeriodMs);
        }

        sum += prvTemperatureData_st.DegreeCels;
        count++;
        /*Find average temperature now doing a simple average later on we will average 100 to 500 samples using circular queue*/
        averageTemperature = sum/count;

        /*Find minimum temperature*/
        if(minTemperature > prvTemperatureData_st.DegreeCels)
        {
            minTemperature = prvTemperatureData_st.DegreeCels;
        }
        /*Find maximum temperature*/
        if(maxTemperature < prvTemperatureData_st.DegreeCels)
        {
            maxTemperature = prvTemperatureData_st.DegreeCels;
        }

        now = xTaskGetTickCount();
        uiModel.sequence = count;
        uiModel.tick_count = now;
        uiModel.sample_count = count;
        uiModel.average_temperature_centi_c = averageTemperature;
        uiModel.min_temperature_centi_c = minTemperature;
        uiModel.max_temperature_centi_c = maxTemperature;
        uiModel.reporting_enabled = reportingEnabled;
        uiModel.report_period_ms = reportPeriodMs;
        configASSERT(xQueueOverwrite(uiModelQueueHandle, &uiModel) == pdPASS);
        g_ui_model_publish_count++;

        if(reportingEnabled &&
           (now - lastSendTime) >= pdMS_TO_TICKS(reportPeriodMs))
        {
            length = snprintf(message,
                              sizeof(message),
                              "Temperature: %ld.%02ld C | Min: %ld.%02ld C | Max: %ld.%02ld C\r\n",
                              (long)(averageTemperature / 100),
                              labs((long)(averageTemperature % 100)),
                              (long)(minTemperature / 100),
                              labs((long)(minTemperature % 100)),
                              (long)(maxTemperature / 100),
                              labs((long)(maxTemperature % 100)));
            if (length > 0) {
                log_message_send(message, (size_t)length);
            }
            lastSendTime = now;
        }
        else if (!reportingEnabled)
        {
            lastSendTime = now;
        }
      }

    }
}

static void logDataOverUart(void *argument)
{
  char message[LOG_MESSAGE_MAX_SIZE];
  size_t length;

  configASSERT(bsp_log_init(115200));
  configASSERT(bsp_log_rx_interrupt_init(
      configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY));

  (void)argument;

  for(;;)
  {
    length = xMessageBufferReceive(logMessageBufferHandle,
                                   message,
                                   sizeof(message),
                                   portMAX_DELAY);
    if (length > 0U) {
        (void)bsp_log_write((const uint8_t *)message, (uint16_t)length);
    }
  }
}

static void healthTask(void *argument)
{
    TickType_t last_wake_time = xTaskGetTickCount();

    (void)argument;

    for (;;) {
        g_heartbeat_stack_hwm =
            uxTaskGetStackHighWaterMark(heartbeatTaskHandle);

        g_sensor_stack_hwm =
            uxTaskGetStackHighWaterMark(getTemperatureTaskHandle);

        g_processing_stack_hwm =
            uxTaskGetStackHighWaterMark(processTemperatureTaskHandle);

        g_log_stack_hwm =
            uxTaskGetStackHighWaterMark(logDataOverUartHandle);

        g_input_stack_hwm =
            uxTaskGetStackHighWaterMark(inputTaskHandle);

        g_input_event_stack_hwm =
            uxTaskGetStackHighWaterMark(inputEventTaskHandle);

        g_cli_stack_hwm =
            uxTaskGetStackHighWaterMark(cliTaskHandle);

        g_ui_stack_hwm =
            uxTaskGetStackHighWaterMark(uiTaskHandle);

        g_touch_stack_hwm =
            uxTaskGetStackHighWaterMark(touchTaskHandle);

        xTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(2000));
    }
}

static void app_taskQueue_create(void)
{
    TempDegCelciusQueueHandle = xQueueCreate(TEMPERATURE_QUEUE_SIZE,
                                      sizeof(TemperatureSample_t));
    configASSERT(TempDegCelciusQueueHandle != NULL);

    inputEventQueueHandle = xQueueCreate(INPUT_EVENT_QUEUE_SIZE,
                                         sizeof(input_event_t));
    configASSERT(inputEventQueueHandle != NULL);

    appCommandQueueHandle = xQueueCreate(APP_COMMAND_QUEUE_SIZE,
                                         sizeof(app_command_t));
    configASSERT(appCommandQueueHandle != NULL);

    uiModelQueueHandle = xQueueCreate(UI_MODEL_QUEUE_SIZE, sizeof(ui_model_t));
    configASSERT(uiModelQueueHandle != NULL);

    logMessageBufferHandle = xMessageBufferCreate(LOG_MESSAGE_BUFFER_SIZE);
    configASSERT(logMessageBufferHandle != NULL);

    logMessageMutexHandle = xSemaphoreCreateMutex();
    configASSERT(logMessageMutexHandle != NULL);

    cliRxStreamBufferHandle =
        xStreamBufferCreate(CLI_RX_STREAM_BUFFER_SIZE, CLI_RX_TRIGGER_LEVEL);
    configASSERT(cliRxStreamBufferHandle != NULL);
}

static void input_task(void *argument)
{
    input_event_t event;

    (void)argument;

    bsp_user_button_exti_init(configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY);

    for (;;) {
        (void)ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (buttonDebounceOpen) {
            buttonDebounceOpen = false;
            configASSERT(xTimerStart(buttonDebounceTimerHandle, 0) == pdPASS);
            g_button_press_count++;

            event.type = INPUT_EVENT_BUTTON_PRESS;
            event.sequence = g_button_press_count;
            event.tick_count = xTaskGetTickCount();
            event.x = 0U;
            event.y = 0U;
            configASSERT(xQueueSend(inputEventQueueHandle, &event, 0) == pdPASS);
        }
    }
}

static void input_event_task(void *argument)
{
    input_event_t event;
    app_command_t command;

    (void)argument;

    for (;;) {
        configASSERT(xQueueReceive(inputEventQueueHandle,
                                   &event,
                                   portMAX_DELAY) == pdPASS);

        g_last_input_event = event;
        g_button_event_count++;

        if (event.type == INPUT_EVENT_BUTTON_PRESS) {
            command.type = APP_COMMAND_TOGGLE_REPORTING;
            command.source = APP_COMMAND_SOURCE_BUTTON;
            command.sequence = event.sequence;
            command.value = 0U;
            (void)app_command_send(&command);
        } else if (event.type == INPUT_EVENT_TOUCH_PRESS) {
            if (app_ui_lcd_touch_command(event.x, event.y, &command.type)) {
                command.source = APP_COMMAND_SOURCE_TOUCH;
                command.sequence = event.sequence;
                command.value = 0U;
                (void)app_command_send(&command);
            } else {
                g_touch_ignored_count++;
            }
        }
    }
}

static void button_debounce_timer_callback(TimerHandle_t timer)
{
    if (timer == buttonDebounceTimerHandle) {
        buttonDebounceOpen = true;
    }
}

static void cli_task(void *argument)
{
    char command[CLI_LINE_MAX_SIZE];
    size_t length = 0U;
    uint8_t byte;
    bool discarding_line = false;

    (void)argument;

    for (;;) {
        configASSERT(xStreamBufferReceive(cliRxStreamBufferHandle,
                                          &byte,
                                          sizeof(byte),
                                          portMAX_DELAY) == sizeof(byte));

        if ((byte == '\r') || (byte == '\n')) {
            if (!discarding_line && (length > 0U)) {
                command[length] = '\0';
                cli_record_command(command);
                cli_process_command(command);
            }

            length = 0U;
            discarding_line = false;
            continue;
        }

        if (!discarding_line) {
            if (length < (sizeof(command) - 1U)) {
                command[length] = (char)byte;
                length++;
            } else {
                g_cli_line_overflow_count++;
                discarding_line = true;
            }
        }
    }
}

static void ui_task(void *argument)
{
    TickType_t last_wake_time = xTaskGetTickCount();
    ui_model_t model;
    uint32_t previous_sequence = 0U;

    (void)argument;

    g_ui_lcd_ready = app_ui_lcd_init();
    configASSERT(g_ui_lcd_ready);

    for (;;) {
        xTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(UI_REFRESH_PERIOD_MS));

        if (xQueueReceive(uiModelQueueHandle, &model, 0) == pdPASS) {
            if ((previous_sequence > 0U) &&
                (model.sequence > (previous_sequence + 1U))) {
                g_ui_model_coalesced_count +=
                    model.sequence - previous_sequence - 1U;
            }

            previous_sequence = model.sequence;
            g_ui_model = model;
            g_ui_model_update_count++;
            app_ui_lcd_render(&model);
        }
    }
}

static void touch_task(void *argument)
{
    TickType_t last_wake_time = xTaskGetTickCount();
    input_event_t event;
    bool was_pressed = false;
    bool pressed;
    uint16_t x = 0U;
    uint16_t y = 0U;

    (void)argument;

    g_touch_ready = app_touch_init();
    configASSERT(g_touch_ready);

    for (;;) {
        if (app_touch_read(&x, &y, &pressed)) {
            if (pressed && !was_pressed) {
                g_touch_press_count++;
                event.type = INPUT_EVENT_TOUCH_PRESS;
                event.sequence = g_touch_press_count;
                event.tick_count = xTaskGetTickCount();
                event.x = x;
                event.y = y;
                g_last_touch_event = event;
                configASSERT(xQueueSend(inputEventQueueHandle,
                                        &event,
                                        0) == pdPASS);
            }

            was_pressed = pressed;
        } else {
            g_touch_read_error_count++;
        }

        xTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(TOUCH_POLL_PERIOD_MS));
    }
}

static void cli_process_command(const char *command)
{
    app_command_t app_command;
    char *end;
    unsigned long period_ms;
    char message[LOG_MESSAGE_MAX_SIZE];
    int length;

    if (strcmp(command, "help") == 0) {
        length = snprintf(message,
                          sizeof(message),
                          "Commands: help status stacks start stop rate <ms>\r\n");
    } else if (strcmp(command, "status") == 0) {
        length = snprintf(message,
                          sizeof(message),
                          "Status reporting=%s rate=%lu ms button_events=%lu command_drops=%lu log_drops=%lu cli_rx_drops=%lu\r\n",
                          g_telemetry_reporting_enabled ? "on" : "off",
                          (unsigned long)g_telemetry_log_period_ms,
                          (unsigned long)g_button_event_count,
                          (unsigned long)g_app_command_drop_count,
                          (unsigned long)g_log_message_drop_count,
                          (unsigned long)g_cli_rx_drop_count);
    } else if (strcmp(command, "stacks") == 0) {
        length = snprintf(message,
                          sizeof(message),
                          "Stack free words H:%u S:%u P:%u L:%u I:%u E:%u C:%u U:%u T:%u\r\n",
                          (unsigned)g_heartbeat_stack_hwm,
                          (unsigned)g_sensor_stack_hwm,
                          (unsigned)g_processing_stack_hwm,
                          (unsigned)g_log_stack_hwm,
                          (unsigned)g_input_stack_hwm,
                          (unsigned)g_input_event_stack_hwm,
                          (unsigned)g_cli_stack_hwm,
                          (unsigned)g_ui_stack_hwm,
                          (unsigned)g_touch_stack_hwm);
    } else if (strcmp(command, "start") == 0) {
        app_command.type = APP_COMMAND_START_REPORTING;
        app_command.source = APP_COMMAND_SOURCE_CLI;
        app_command.sequence = g_cli_command_count;
        app_command.value = 0U;
        length = app_command_send(&app_command)
                     ? snprintf(message, sizeof(message), "Reporting start requested\r\n")
                     : snprintf(message, sizeof(message), "Command queue full\r\n");
    } else if (strcmp(command, "stop") == 0) {
        app_command.type = APP_COMMAND_STOP_REPORTING;
        app_command.source = APP_COMMAND_SOURCE_CLI;
        app_command.sequence = g_cli_command_count;
        app_command.value = 0U;
        length = app_command_send(&app_command)
                     ? snprintf(message, sizeof(message), "Reporting stop requested\r\n")
                     : snprintf(message, sizeof(message), "Command queue full\r\n");
    } else if (strncmp(command, "rate ", 5U) == 0) {
        period_ms = strtoul(&command[5], &end, 10);
        if ((*end != '\0') ||
            (period_ms < TEMPERATURE_LOG_PERIOD_MIN_MS) ||
            (period_ms > TEMPERATURE_LOG_PERIOD_MAX_MS)) {
            length = snprintf(message,
                              sizeof(message),
                              "Usage: rate <100..60000 ms>\r\n");
        } else {
            app_command.type = APP_COMMAND_SET_REPORT_PERIOD_MS;
            app_command.source = APP_COMMAND_SOURCE_CLI;
            app_command.sequence = g_cli_command_count;
            app_command.value = (uint32_t)period_ms;
            length = app_command_send(&app_command)
                         ? snprintf(message,
                                    sizeof(message),
                                    "Reporting rate change requested\r\n")
                         : snprintf(message,
                                    sizeof(message),
                                    "Command queue full\r\n");
        }
    } else {
        length = snprintf(message,
                          sizeof(message),
                          "Unknown command: %s\r\n",
                          command);
    }

    if (length > 0) {
        log_message_send(message, (size_t)length);
    }
}

static bool app_command_send(const app_command_t *command)
{
    if (xQueueSend(appCommandQueueHandle, command, 0) != pdPASS) {
        g_app_command_drop_count++;
        return false;
    }

    return true;
}

static void app_command_apply(const app_command_t *command,
                              bool *reporting_enabled,
                              uint32_t *report_period_ms)
{
    switch (command->type) {
    case APP_COMMAND_TOGGLE_REPORTING:
        *reporting_enabled = !*reporting_enabled;
        break;
    case APP_COMMAND_START_REPORTING:
        *reporting_enabled = true;
        break;
    case APP_COMMAND_STOP_REPORTING:
        *reporting_enabled = false;
        break;
    case APP_COMMAND_SET_REPORT_PERIOD_MS:
        *report_period_ms = command->value;
        g_telemetry_log_period_ms = *report_period_ms;
        break;
    default:
        return;
    }

    g_telemetry_reporting_enabled = *reporting_enabled;
    g_last_app_command = *command;
    g_app_command_processed_count++;
}

static void cli_record_command(const char *command)
{
    size_t index;

    for (index = 0U;
         (index < (CLI_LINE_MAX_SIZE - 1U)) && (command[index] != '\0');
         index++) {
        g_last_cli_command[index] = command[index];
    }

    g_last_cli_command[index] = '\0';
    g_cli_command_count++;
}

static void log_message_send(const char *message, size_t length)
{
    size_t sent;

    if (length >= LOG_MESSAGE_MAX_SIZE) {
        length = LOG_MESSAGE_MAX_SIZE - 1U;
    }

    configASSERT(xSemaphoreTake(logMessageMutexHandle, portMAX_DELAY) == pdPASS);
    sent = xMessageBufferSend(logMessageBufferHandle, message, length, 0);
    configASSERT(xSemaphoreGive(logMessageMutexHandle) == pdPASS);
    if (sent != length) {
        g_log_message_drop_count++;
    }
}

void bsp_log_rx_byte_callback(uint8_t byte)
{
    BaseType_t higher_priority_task_woken = pdFALSE;
    size_t sent;

    sent = xStreamBufferSendFromISR(cliRxStreamBufferHandle,
                                    &byte,
                                    sizeof(byte),
                                    &higher_priority_task_woken);
    if (sent == sizeof(byte)) {
        g_cli_rx_byte_count++;
    } else {
        g_cli_rx_drop_count++;
    }

    portYIELD_FROM_ISR(higher_priority_task_woken);
}

void HAL_GPIO_EXTI_Callback(uint16_t gpio_pin)
{
    BaseType_t higher_priority_task_woken = pdFALSE;

    if (bsp_user_button_exti_pin_matches(gpio_pin) && buttonDebounceOpen) {
        vTaskNotifyGiveFromISR(inputTaskHandle, &higher_priority_task_woken);
        portYIELD_FROM_ISR(higher_priority_task_woken);
    }
}
