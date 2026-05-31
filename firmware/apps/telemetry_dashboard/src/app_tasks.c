#include "FreeRTOS.h"
#include "app_messages.h"
#include "app_tasks.h"
#include "bsp.h"
#include "message_buffer.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"
#include "timers.h"
#include <stdio.h>
#include <stdlib.h>

#define HEARTBEAT_STACK_WORDS           256U
#define GET_TEMPERATURE_STACK_WORDS     256U
#define PROCESS_TEMPERATURE_STACK_WORDS 256U
#define PROCESS_UART_LOG_STACK_WORDS    384U
#define TASK_HEALTH_STACK_WORDS         256U
#define INPUT_STACK_WORDS               256U
#define INPUT_EVENT_STACK_WORDS         256U

#define HEARTBEAT_PRIORITY              (tskIDLE_PRIORITY + 1U)
#define GET_TEMPERATURE_PRIORITY        (tskIDLE_PRIORITY + 1U)
#define PROCESS_TEMPERATURE_PRIORITY    (tskIDLE_PRIORITY + 1U)
#define PROCESS_UART_LOG_PRIORITY       (tskIDLE_PRIORITY + 1U)
#define STACK_HEALTH_LOG_PRIORITY       (tskIDLE_PRIORITY + 1U)
#define INPUT_PRIORITY                  (tskIDLE_PRIORITY + 2U)
#define INPUT_EVENT_PRIORITY            (tskIDLE_PRIORITY + 1U)

#define TEMPERATURE_QUEUE_SIZE             10U
#define INPUT_EVENT_QUEUE_SIZE              8U
#define TELEMETRY_CONTROL_QUEUE_SIZE         1U
#define LOG_MESSAGE_BUFFER_SIZE            512U
#define LOG_MESSAGE_MAX_SIZE               160U
#define TEMPERATURE_LOG_PERIOD_MS          1000U
#define BUTTON_DEBOUNCE_MS                  500U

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

static QueueHandle_t TempDegCelciusQueueHandle;
static QueueHandle_t inputEventQueueHandle;
static QueueHandle_t telemetryControlQueueHandle;
static MessageBufferHandle_t logMessageBufferHandle;
static SemaphoreHandle_t logMessageMutexHandle;
static TimerHandle_t buttonDebounceTimerHandle;
static volatile bool buttonDebounceOpen = true;

volatile configSTACK_DEPTH_TYPE g_heartbeat_stack_hwm;
volatile configSTACK_DEPTH_TYPE g_sensor_stack_hwm;
volatile configSTACK_DEPTH_TYPE g_processing_stack_hwm;
volatile configSTACK_DEPTH_TYPE g_log_stack_hwm;
volatile configSTACK_DEPTH_TYPE g_input_stack_hwm;
volatile configSTACK_DEPTH_TYPE g_input_event_stack_hwm;
volatile uint32_t g_button_press_count;
volatile uint32_t g_button_event_count;
volatile input_event_t g_last_input_event;
volatile bool g_telemetry_reporting_enabled = true;
volatile uint32_t g_log_message_drop_count;

static void heartbeat_task(void *argument);
static void app_taskQueue_create(void);
static void getTemperature_task(void *argument);
static void processTemperature(void *argument);
static void logDataOverUart(void *argument);
static void healthTask(void *argument);
static void input_task(void *argument);
static void input_event_task(void *argument);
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
    telemetry_control_t control;
    bool reportingEnabled;
    char message[LOG_MESSAGE_MAX_SIZE];
    int length;

    (void)argument;

    count = 0;
    sum = 0;
    reportingEnabled = true;
    lastSendTime = xTaskGetTickCount();
    minTemperature = INT32_MAX;
    maxTemperature = INT32_MIN;
    averageTemperature = 0;

    for(;;)
    {
      if( pdPASS == xQueueReceive(TempDegCelciusQueueHandle, &prvTemperatureData_st, portMAX_DELAY))
      {
        if (xQueueReceive(telemetryControlQueueHandle, &control, 0) == pdPASS)
        {
            reportingEnabled = control.reporting_enabled;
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
        if(reportingEnabled &&
           (now - lastSendTime) >= pdMS_TO_TICKS(TEMPERATURE_LOG_PERIOD_MS))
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
    char message[LOG_MESSAGE_MAX_SIZE];
    int length;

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

        length = snprintf(message,
                          sizeof(message),
                          "Stack free words H:%u S:%u P:%u L:%u I:%u E:%u\r\n",
                          (unsigned)g_heartbeat_stack_hwm,
                          (unsigned)g_sensor_stack_hwm,
                          (unsigned)g_processing_stack_hwm,
                          (unsigned)g_log_stack_hwm,
                          (unsigned)g_input_stack_hwm,
                          (unsigned)g_input_event_stack_hwm);
        if (length > 0) {
            log_message_send(message, (size_t)length);
        }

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

    telemetryControlQueueHandle = xQueueCreate(TELEMETRY_CONTROL_QUEUE_SIZE,
                                                sizeof(telemetry_control_t));
    configASSERT(telemetryControlQueueHandle != NULL);

    logMessageBufferHandle = xMessageBufferCreate(LOG_MESSAGE_BUFFER_SIZE);
    configASSERT(logMessageBufferHandle != NULL);

    logMessageMutexHandle = xSemaphoreCreateMutex();
    configASSERT(logMessageMutexHandle != NULL);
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
            configASSERT(xQueueSend(inputEventQueueHandle, &event, 0) == pdPASS);
        }
    }
}

static void input_event_task(void *argument)
{
    input_event_t event;
    telemetry_control_t control;
    bool reportingEnabled = true;

    (void)argument;

    for (;;) {
        configASSERT(xQueueReceive(inputEventQueueHandle,
                                   &event,
                                   portMAX_DELAY) == pdPASS);

        g_last_input_event = event;
        g_button_event_count++;

        if (event.type == INPUT_EVENT_BUTTON_PRESS) {
            reportingEnabled = !reportingEnabled;
            g_telemetry_reporting_enabled = reportingEnabled;

            control.reporting_enabled = reportingEnabled;
            control.sequence = event.sequence;
            configASSERT(xQueueOverwrite(telemetryControlQueueHandle,
                                         &control) == pdPASS);
        }
    }
}

static void button_debounce_timer_callback(TimerHandle_t timer)
{
    if (timer == buttonDebounceTimerHandle) {
        buttonDebounceOpen = true;
    }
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

void HAL_GPIO_EXTI_Callback(uint16_t gpio_pin)
{
    BaseType_t higher_priority_task_woken = pdFALSE;

    if (bsp_user_button_exti_pin_matches(gpio_pin) && buttonDebounceOpen) {
        vTaskNotifyGiveFromISR(inputTaskHandle, &higher_priority_task_woken);
        portYIELD_FROM_ISR(higher_priority_task_woken);
    }
}
