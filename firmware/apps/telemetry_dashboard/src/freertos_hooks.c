#include "FreeRTOS.h"
#include "task.h"

static void stop_in_debugger(void)
{
    taskDISABLE_INTERRUPTS();

    for (;;) {
    }
}

void vApplicationMallocFailedHook(void)
{
    stop_in_debugger();
}

void vApplicationStackOverflowHook(TaskHandle_t task, char *task_name)
{
    (void)task;
    (void)task_name;

    stop_in_debugger();
}

void vAssertCalled(const char *file, int line)
{
    (void)file;
    (void)line;

    stop_in_debugger();
}

void vApplicationGetIdleTaskMemory(StaticTask_t **tcb,
                                   StackType_t **stack,
                                   configSTACK_DEPTH_TYPE *stack_size)
{
    static StaticTask_t idle_tcb;
    static StackType_t idle_stack[configMINIMAL_STACK_SIZE];

    *tcb = &idle_tcb;
    *stack = idle_stack;
    *stack_size = configMINIMAL_STACK_SIZE;
}

void vApplicationGetTimerTaskMemory(StaticTask_t **tcb,
                                    StackType_t **stack,
                                    configSTACK_DEPTH_TYPE *stack_size)
{
    static StaticTask_t timer_tcb;
    static StackType_t timer_stack[configTIMER_TASK_STACK_DEPTH];

    *tcb = &timer_tcb;
    *stack = timer_stack;
    *stack_size = configTIMER_TASK_STACK_DEPTH;
}
