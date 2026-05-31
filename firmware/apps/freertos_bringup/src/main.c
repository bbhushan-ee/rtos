#include "FreeRTOS.h"
#include "bsp.h"
#include "stm32f7xx_hal.h"
#include "task.h"
#include "queue.h"
#include "stream_buffer.h"
#include "semphr.h"
#include "timers.h"
#include <stdio.h>
#define HEARTBEAT_STACK_WORDS 256U
#define BUTTON_STACK_WORDS    256U
#define MONITOR_STACK_WORDS   384U

#define EVENT_PROCESS_STREAM_BUFF_SIZE 256
#define TRIGGER_LEVEL 1

#define HEARTBEAT_PRIORITY    (tskIDLE_PRIORITY + 1U)
#define BUTTON_PRIORITY       (tskIDLE_PRIORITY + 2U)
#define MONITOR_PRIORITY      (tskIDLE_PRIORITY + 1U)

#define LOG_BUFFER_COUNT    3U
#define LOG_BUFFER_SIZE     96U


static TaskHandle_t  HeartbeatTaskHandle;
static TaskHandle_t  ButtonTaskHandle;
static TaskHandle_t  MonitorTaskHandle;
static TaskHandle_t  EventProcessTaskHandle;
static TaskHandle_t  UartTaskHandle;
static TaskHandle_t  StatsTaskHandle;


static StreamBufferHandle_t EventProcessStreamBufferHandle;

static void system_clock_config(void);
static void heartbeat_task(void *argument);
static void button_task(void *argument);
static void monitor_task(void *argument);
static void uart_task(void *argument);
static void event_processing_task(void *argument);
static void stats_task(void *argument);
static uint32_t ButtonCount;
static uint32_t MonitorTaskCounts;
static QueueHandle_t eventQueueHandle;


typedef enum{
  APP_EVENT_HEALTH_TASK,
  APP_EVENT_HEARTBEAT,
  APP_EVENT_BUTTON
}app_event_type_t;

typedef struct{
  app_event_type_t type;
  uint32_t value;
  TickType_t tick;
}app_event_t;

typedef struct{
  uint32_t total_events;
  uint32_t heartbeat_events;
  uint32_t monitor_events;
  uint32_t button_events;
}app_stats_t;

#define EVENT_QUEUE_SIZE 10

static app_stats_t AppStats;
static SemaphoreHandle_t StatsMutexHandle;
static SemaphoreHandle_t LogBufferMutexHandle;
static SemaphoreHandle_t LogBufferSemHandle;
static char LogBuffers[LOG_BUFFER_COUNT][LOG_BUFFER_SIZE];
static bool LogBuffUsed[LOG_BUFFER_COUNT];
static TimerHandle_t ButtonDebounceTimerHandle;
static volatile bool ButtonDebounceOpen = true;

static void button_debounce_timer_callback(TimerHandle_t timer)
{
  if(ButtonDebounceTimerHandle == timer)
  {
    ButtonDebounceOpen = true;
  }
}

static char* LogBufferAcquire(void)
{
  char *buffer = NULL;
  xSemaphoreTake(LogBufferSemHandle, portMAX_DELAY);

  xSemaphoreTake(LogBufferMutexHandle, portMAX_DELAY);

  for(uint8_t i=0; i < LOG_BUFFER_COUNT; i++)
  {
    if(LogBuffUsed[i] == false)
    {
      LogBuffUsed[i] = true;
      buffer = LogBuffers[i];
      break;
    }
  }
  xSemaphoreGive(LogBufferMutexHandle);
  configASSERT(buffer != NULL);
  return buffer;
}

static void LogBufferRelease(char *buffer)
{
  xSemaphoreTake(LogBufferMutexHandle, portMAX_DELAY);

  for(uint8_t i=0; i < LOG_BUFFER_COUNT;i++)
  {
    if(buffer == &LogBuffers[i][0] && LogBuffUsed[i] == true)
    {
      LogBuffUsed[i] = false;
      xSemaphoreGive(LogBufferSemHandle);
    }
  }
  xSemaphoreGive(LogBufferMutexHandle);
}


int main(void)
{
    HAL_Init();
    system_clock_config();
    bsp_board_init();
    bsp_led_init(BSP_LED1);

    BaseType_t Ok;

    Ok = xTaskCreate(heartbeat_task, "Heart Beat Task", HEARTBEAT_STACK_WORDS, NULL, HEARTBEAT_PRIORITY, &HeartbeatTaskHandle);

    configASSERT(Ok == pdTRUE);

    Ok = xTaskCreate(button_task, "Button press Task", BUTTON_STACK_WORDS, NULL, BUTTON_PRIORITY, &ButtonTaskHandle);

    configASSERT(Ok == pdTRUE);

    Ok = xTaskCreate(monitor_task, "Stack Monitor Task", MONITOR_STACK_WORDS, NULL, MONITOR_PRIORITY, &MonitorTaskHandle);

    configASSERT(Ok == pdTRUE);

    Ok = xTaskCreate(event_processing_task, "Event processing task", 256, NULL, MONITOR_PRIORITY, &EventProcessTaskHandle);

    configASSERT(Ok == pdTRUE);

    Ok = xTaskCreate(uart_task, "Uart task", 256, NULL, MONITOR_PRIORITY, &UartTaskHandle);

    configASSERT(Ok == pdTRUE);

    Ok = xTaskCreate(stats_task, "stats task", 256, NULL, MONITOR_PRIORITY, &StatsTaskHandle);

    configASSERT(Ok == pdTRUE);

    eventQueueHandle = xQueueCreate(EVENT_QUEUE_SIZE, sizeof(app_event_t));

    configASSERT(NULL != eventQueueHandle);

    EventProcessStreamBufferHandle = xStreamBufferCreate(EVENT_PROCESS_STREAM_BUFF_SIZE, TRIGGER_LEVEL);

    configASSERT(EventProcessStreamBufferHandle != NULL);

    StatsMutexHandle = xSemaphoreCreateMutex();

    configASSERT(NULL != StatsMutexHandle);

    LogBufferMutexHandle = xSemaphoreCreateMutex();

    configASSERT(NULL != LogBufferMutexHandle);

    LogBufferSemHandle = xSemaphoreCreateCounting(LOG_BUFFER_COUNT, LOG_BUFFER_COUNT);

    configASSERT(NULL != LogBufferSemHandle);

    ButtonDebounceTimerHandle = xTimerCreate("ButtonDebounce", pdMS_TO_TICKS(500), pdFALSE, NULL, button_debounce_timer_callback);

    configASSERT(NULL != ButtonDebounceTimerHandle);

    vTaskStartScheduler();

    configASSERT(0);

    for(;;)
    {
        /*control never reach there*/
    }

}



static void system_clock_config(void)
{
    /*
     * First bring-up stays on the reset HSI clock. The BSP clock driver can
     * later move this to the board HSE/PLL once the RTOS baseline is stable.
     */
    SystemCoreClockUpdate();
}

static void uart_task(void *argument)
{
  char msg[64];
  size_t DataLength;
  bsp_log_init(115200);
  (void)argument;
  for(;;)
  {
    DataLength = xStreamBufferReceive(EventProcessStreamBufferHandle, msg, sizeof(msg), portMAX_DELAY);
    if( 0 != DataLength)
    {
      /*Send data over uart*/
      bsp_log_write((const uint8_t *)&msg[0], (uint16_t)DataLength);
    }
  }

}

static void event_processing_task(void *argument)
{
  app_event_t prvAppEvent;
   char *buffer;
   size_t Length;
  (void)argument;

  TaskHandle_t taskhandle[] ={MonitorTaskHandle, HeartbeatTaskHandle, ButtonTaskHandle};

  for(;;)
  {
    xQueueReceive(eventQueueHandle,&prvAppEvent, portMAX_DELAY);

    xSemaphoreTake(StatsMutexHandle, portMAX_DELAY);
    AppStats.total_events++;

    switch(prvAppEvent.type)
    {
      case APP_EVENT_BUTTON:
        AppStats.button_events++;
        break;
      case APP_EVENT_HEALTH_TASK:
        AppStats.monitor_events++;
        break;
      case APP_EVENT_HEARTBEAT:
        AppStats.heartbeat_events++;
        break;
      default:
        break;
    }

    xSemaphoreGive(StatsMutexHandle);

    buffer = LogBufferAcquire();
    /*format string and send it using stream buffer*/
    Length = snprintf(buffer,
                      LOG_BUFFER_SIZE,
                      "%s value=%lu tick=%lu\r\n",
                      pcTaskGetName(taskhandle[(uint8_t)prvAppEvent.type]),
                      (unsigned long)prvAppEvent.value,
                      (unsigned long)prvAppEvent.tick);

    xStreamBufferSend(EventProcessStreamBufferHandle, buffer, Length, pdMS_TO_TICKS(10));
    LogBufferRelease(buffer);
  }
}

static void heartbeat_task(void *argument)
{
  (void)argument;

  static uint32_t PrvButtonCount;

  TickType_t prvWakeTime = xTaskGetTickCount();
  app_event_t prvAppEvent;

  for(;;)
  {
    bsp_led_toggle(BSP_LED1);

    // if(PrvButtonCount != ButtonCount)
    // {
    //     PrvButtonCount = ButtonCount;
    //     if(true == prvBlinkSlow)
    //         prvBlinkSlow = false;
    //     else
    //         prvBlinkSlow = true;
    // }

    // if(prvBlinkSlow)
    // {
    //     xTaskDelayUntil(&prvWakeTime, pdMS_TO_TICKS(500));
    // }
    // else
    // {
    //     xTaskDelayUntil(&prvWakeTime, pdMS_TO_TICKS(100));
    // }
  PrvButtonCount++;
  prvAppEvent.tick  = xTaskGetTickCount();
  prvAppEvent.type  = APP_EVENT_HEARTBEAT;
  prvAppEvent.value = PrvButtonCount;

  (void)xQueueSend(eventQueueHandle, &prvAppEvent, 0);

  xTaskDelayUntil(&prvWakeTime, pdMS_TO_TICKS(1000));


  }

}

static void button_task(void *argument)
{

  app_event_t prvApp_event;
  /*configure button in external interrupt mode*/
  bsp_user_button_exti_init(configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY);
  (void) argument;
  for(;;)
  {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    if(ButtonDebounceOpen)
    {
      ButtonDebounceOpen = false;
      configASSERT(pdPASS == xTimerStart(ButtonDebounceTimerHandle, 0));

      ButtonCount++;

      prvApp_event.tick  = xTaskGetTickCount();
      prvApp_event.type  = APP_EVENT_BUTTON;
      prvApp_event.value = ButtonCount;

      xQueueSend(eventQueueHandle, &prvApp_event, pdMS_TO_TICKS(10));
    }

  }
}

static void monitor_task(void *argument)
{
  // configSTACK_DEPTH_TYPE HeartBeatTaskFreeWords;
  // configSTACK_DEPTH_TYPE ButtonTaskFreeWords;
  // configSTACK_DEPTH_TYPE MonitorTaskFreeWords;
  TickType_t  prvWakeTime = xTaskGetTickCount();
  app_event_t prvAppEvent;
  (void) argument;
  for(;;)
  {
    MonitorTaskCounts++;
    prvAppEvent.tick  = xTaskGetTickCount();
    prvAppEvent.type  = APP_EVENT_HEALTH_TASK;
    prvAppEvent.value = MonitorTaskCounts;
    (void)xQueueSend(eventQueueHandle, &prvAppEvent, 0);
    xTaskDelayUntil(&prvWakeTime, pdMS_TO_TICKS(500));
  }
}

static void stats_task(void *argument)
{
  size_t Length;
  TickType_t prvWakeTime;
  app_stats_t prvAppStats;
  prvWakeTime = xTaskGetTickCount();
  char* log_buffer;
  (void)argument;

  for(;;)
  {
    xSemaphoreTake(StatsMutexHandle, portMAX_DELAY);
    prvAppStats.button_events = AppStats.button_events;
    prvAppStats.heartbeat_events = AppStats.heartbeat_events;
    prvAppStats.monitor_events = AppStats.monitor_events;
    prvAppStats.total_events   = AppStats.total_events;
    xSemaphoreGive(StatsMutexHandle);

    log_buffer = LogBufferAcquire();

    Length = snprintf(log_buffer,
                      LOG_BUFFER_SIZE,
                      "Stats total=%lu heartbeat=%lu monitor=%lu button=%lu\r\n",
                      (unsigned long)prvAppStats.total_events,
                      (unsigned long)prvAppStats.heartbeat_events,
                      (unsigned long)prvAppStats.monitor_events,
                      (unsigned long)prvAppStats.button_events);

    xStreamBufferSend(EventProcessStreamBufferHandle, log_buffer, Length, pdMS_TO_TICKS(10));

    LogBufferRelease(log_buffer);

    xTaskDelayUntil(&prvWakeTime, pdMS_TO_TICKS(2000));
  }

}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    BaseType_t higher_priority_task_woken = pdFALSE;

    if (GPIO_Pin == GPIO_PIN_11 && ButtonDebounceOpen) {
      vTaskNotifyGiveFromISR(ButtonTaskHandle, &higher_priority_task_woken);
      portYIELD_FROM_ISR(higher_priority_task_woken);
    }
}
