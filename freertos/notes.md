# FreeRTOS Notes

Use this file as a running engineering notebook.

## `FreeRTOSConfig.h` Checklist

Use this checklist before starting a FreeRTOS project or importing a board
support package. Treat the file as part of the system design, not boilerplate.

```c
/* Scheduling policy: choose preemptive scheduling for normal RTOS designs. */
#define configUSE_PREEMPTION                    1

/* Tick rate: defines the kernel time quantum and delay granularity. */
#define configTICK_RATE_HZ                      1000

/* Priority range: verify that every application priority fits this count. */
#define configMAX_PRIORITIES                    5

/* Idle task stack: not the default for every task, but still must be valid. */
#define configMINIMAL_STACK_SIZE                128

/* Heap size: must cover task stacks, queues, timers, semaphores, and other
   dynamically allocated kernel objects if dynamic allocation is enabled. */
#define configTOTAL_HEAP_SIZE                   (16 * 1024)

/* Allocation model: decide whether the product allows dynamic allocation,
   static allocation, or both. */
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configSUPPORT_STATIC_ALLOCATION         1

/* Assertions: keep enabled during bring-up and production debug builds. */
#define configASSERT(x)                         /* project-specific assert */

/* Stack overflow checks: enable and implement vApplicationStackOverflowHook. */
#define configCHECK_FOR_STACK_OVERFLOW          2

/* Malloc failure hook: enable if dynamic allocation is used. */
#define configUSE_MALLOC_FAILED_HOOK            1

/* Runtime/task visibility: useful once the scheduler is running. */
#define configUSE_TRACE_FACILITY                1
#define configUSE_STATS_FORMATTING_FUNCTIONS    1

/* Cortex-M interrupt priority rules: must match the MCU priority-bit layout
   and the FreeRTOS port. ISRs that call FromISR APIs must run at or below
   configMAX_SYSCALL_INTERRUPT_PRIORITY urgency. */
#define configPRIO_BITS                         /* from CMSIS or MCU docs */
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY /* board-specific */
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY /* board-specific */
#define configKERNEL_INTERRUPT_PRIORITY         /* derived from library value */
#define configMAX_SYSCALL_INTERRUPT_PRIORITY    /* derived from library value */
```

Questions to answer for each project:

- Is preemption enabled, and is that what the design assumes?
- What tick rate is needed, and what timing precision does it actually provide?
- How many task priorities are enough without making priority assignment messy?
- Are task stacks allocated statically, dynamically, or both?
- Which heap implementation is used, and why?
- Are `configASSERT`, stack overflow hooks, and malloc failure hooks wired to a
  fault-reporting path?
- Which interrupt priorities may call FreeRTOS `FromISR` APIs?
- Are optional APIs enabled because the application needs them, or just because
  a template left them on?

## Configuration Decisions

- Board target: STM32F746G-DISCO
- Build target: `firmware/apps/freertos_bringup`
- `configUSE_PREEMPTION`: `1`
- `configTICK_RATE_HZ`: `1000`
- `configMAX_PRIORITIES`: `7`
- `configMINIMAL_STACK_SIZE`: `256` words
- Heap implementation: `heap_4.c`
- Dynamic allocation: enabled for early learning exercises
- Static allocation: enabled so production-style task/object ownership can be
  introduced later
- First clock policy: HSI/reset clock for bring-up; move HSE/PLL into BSP later

## Interrupt Rules

- `configPRIO_BITS`: `4`
- `configLIBRARY_LOWEST_INTERRUPT_PRIORITY`: `15`
- `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`: `5`
- ISRs that call FreeRTOS `FromISR` APIs must use a logical NVIC priority value
  of `5` or larger, where larger numbers are lower urgency on Cortex-M.
- More urgent ISRs may exist, but they must not call FreeRTOS APIs.

## Task Creation and Task Priorities

The first flashed app created two tasks:

| Task | Stack | Priority | Blocking point |
| --- | --- | --- | --- |
| `led` | 256 words | `tskIDLE_PRIORITY + 1` | `vTaskDelayUntil()` every 500 ms |
| `alive` | 256 words | `tskIDLE_PRIORITY + 1` | `vTaskDelay()` every 1000 ms |

Next exercise:

```text
Design three tasks with names, stack sizes, priorities, and expected blocking
points.
```

Completed STM32F746G-DISCO starting design:

| Task | Stack | Priority | Blocking point | Purpose |
| --- | --- | --- | --- | --- |
| `heartbeat` | 256 words | `tskIDLE_PRIORITY + 1` | `vTaskDelayUntil()` every 500 ms or 100 ms | Toggle LD1 at a stable human-visible period. |
| `button` | 256 words | `tskIDLE_PRIORITY + 2` | `vTaskDelayUntil()` every 50 ms | Poll B1, count press edges, and toggle fast heartbeat mode. |
| `monitor` | 384 words | `tskIDLE_PRIORITY + 1` | `vTaskDelay()` every 1000 ms | Count liveness and inspect stack high-water marks. |

Keep priorities boring at first. The button task can be above the heartbeat
because it represents user input, but it must still block most of the time.

Debugger watch variables:

| Variable | Meaning |
| --- | --- |
| `g_heartbeat_count` | Increments every heartbeat cycle. |
| `g_button_poll_count` | Increments every 50 ms button poll. |
| `g_button_press_count` | Increments on detected B1 press edges. |
| `g_button_is_pressed` | Current sampled button state. |
| `g_fast_heartbeat_enabled` | `1` means heartbeat period is 100 ms. |
| `g_monitor_count` | Increments every monitor cycle. |
| `g_heartbeat_stack_hwm` | Heartbeat stack high-water mark in words. |
| `g_button_stack_hwm` | Button stack high-water mark in words. |
| `g_monitor_stack_hwm` | Monitor stack high-water mark in words. |

Review notes before relying on the task exercise result:

- Make stack high-water values debugger-visible instead of local-only.
- Treat the button counter as shared state, for now at least `volatile`.
- Count the B1 press edge, not the release edge.
- Add an assert or infinite loop after `vTaskStartScheduler()` in case it
  returns.

## `vTaskDelay` vs `vTaskDelayUntil`

Both APIs block the current task, but they express different timing models.

`vTaskDelay()` is relative:

```c
for (;;) {
    do_work();
    vTaskDelay(pdMS_TO_TICKS(500));
}
```

The next wake time is measured from when the task calls `vTaskDelay()`. If
`do_work()` takes time, the loop period becomes:

```text
work time + delay time
```

`vTaskDelayUntil()` is absolute/periodic:

```c
TickType_t last_wake = xTaskGetTickCount();

for (;;) {
    do_work();
    vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(500));
}
```

The next wake time is measured from the previous scheduled wake time. That makes
it the better default for periodic tasks like sampling, heartbeats, and control
loops.

Exercise:

```text
Write two periodic blink loops and explain which one drifts.
```

Board version:

1. Keep one task using `vTaskDelayUntil()` with a 500 ms period.
2. Add or temporarily switch another task to use `vTaskDelay()` with a 500 ms
   delay.
3. Add a small artificial workload before the delay, such as a bounded counting
   loop or a short helper function.
4. Record which task keeps a steadier period and why.

Expected answer:

```text
The vTaskDelay() loop drifts because each period includes the execution time of
the work before the delay.

The vTaskDelayUntil() loop does not accumulate that drift as long as the work
finishes before the next scheduled period.
```

## Queues, Stream Buffers, and Message Buffers

These three objects all move data between contexts, but they fit different data
shapes.

Use a queue when each item has a fixed meaning and fixed size:

```text
sensor_sample_t
button_event_t
command_t
```

A queue copies complete items into kernel-managed storage. It is a good default
for producer-consumer task designs because it gives ownership transfer,
blocking, and backpressure.

Use a stream buffer for a byte stream:

```text
UART RX bytes
raw binary stream
ADC byte stream
```

A stream buffer moves a sequence of bytes. It does not preserve message
boundaries by itself; the consumer must parse the stream.

Use a message buffer for variable-length messages:

```text
log line
encoded packet
CLI command string
```

A message buffer preserves message boundaries while allowing each message to
have a different length.

Exercise:

```text
Choose the right primitive for sensor samples, UART bytes, and variable-length
log messages.
```

Expected mapping:

| Data | Best primitive | Why |
| --- | --- | --- |
| Sensor samples | Queue | Each sample is a fixed-size item and should be processed as a complete unit. |
| UART bytes | Stream buffer | UART RX is naturally a byte stream, especially before framing/parsing. |
| Variable-length log messages | Message buffer | Each log message should stay intact but may have a different length. |

Board exercise idea:

```text
Create a SensorTask that sends a fixed-size sample struct to a queue every
100 ms. Create a ConsumerTask that blocks on the queue and records the latest
sample in debugger-visible variables.
```

## Synchronization Lab: Queue, Stream Buffer, Mutexes, and Semaphores

Current lab app:

```text
firmware/apps/freertos_bringup
```

Lab architecture:

```text
Heartbeat/Monitor/Button events
        |
        v
event queue -> event processor -> UART stream buffer -> UART task -> UART

shared stats <-> stats mutex
log records  <-> log mutex
button EXTI  -> binary semaphore -> button event task -> event queue
log buffers  <-> counting semaphore + bookkeeping mutex
```

Key lessons so far:

- Queue: fixed-size structured events such as `app_event_t`.
- Stream buffer: byte pipe for UART text; it does not preserve message
  boundaries.
- Log mutex: keeps one complete log record from being interleaved with another
  writer's record.
- Stats mutex: protects shared stats data; copy under the mutex, then format
  and log after releasing it.
- Binary semaphore: signals that one button event happened; the ISR gives the
  semaphore and the task does the real work.
- Counting semaphore: tracks how many reusable log/data buffers are available.
  A separate mutex protects the array that records which exact buffer is in use.

Stream buffer rule:

```text
xStreamBufferSend() can send fewer bytes than requested.
Always check the returned byte count, or use a helper that loops until all bytes
are sent.
```

ISR-to-task handoff rule:

```text
Task context: use xSemaphoreGive().
ISR context: use xSemaphoreGiveFromISR().
```

On Cortex-M, an ISR that calls FreeRTOS `FromISR` APIs must have an NVIC
priority numerically equal to or greater than
`configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`.

For this project:

```text
Allowed FreeRTOS-calling ISR priorities: 5..15
Not allowed for FreeRTOS API calls:      0..4
```

The `higher_priority_task_woken` variable lets a `FromISR` API report whether a
higher-priority task was unblocked. Passing it to `portYIELD_FROM_ISR()` lets
that task run immediately after the interrupt exits instead of waiting until a
later scheduling point.

Button EXTI BSP support added:

```c
void bsp_user_button_exti_init(uint32_t preempt_priority);
void bsp_user_button_exti_irq_handler(void);
bool bsp_user_button_exti_pin_matches(uint16_t gpio_pin);
```

The STM32F746G-DISCO user button is on PI11 and uses `EXTI15_10_IRQHandler()`.

Completed buffer-pool exercise:

```text
Add a counting semaphore backed reusable log/data buffer pool.
```

The counting semaphore should track how many buffers are available. A separate
mutex should protect the bookkeeping array that marks which exact buffer is in
use.

Review checklist for the buffer pool:

- Create with `xSemaphoreCreateCounting(LOG_BUFFER_COUNT, LOG_BUFFER_COUNT)`.
- Acquire: take counting semaphore, lock bookkeeping mutex, mark one buffer
  used, unlock bookkeeping mutex.
- Release: lock bookkeeping mutex, mark the buffer free, unlock bookkeeping
  mutex, then give the counting semaphore.
- Assert on invalid release so the semaphore count cannot drift away from real
  buffer ownership.
- Use `LOG_BUFFER_SIZE` for `snprintf`; `sizeof(pointer)` is not the buffer
  size.
- Keep UART output going through the stream buffer and UART owner task.

Current next exercise:

```text
Priority inversion and priority inheritance.
```

Priority inversion shape:

```text
Low-priority task owns a mutex.
High-priority task blocks waiting for it.
Medium-priority task runs and prevents the low-priority owner from releasing
the mutex.
```

FreeRTOS mutexes provide priority inheritance: while the high-priority task is
blocked on the mutex, the low-priority owner can temporarily inherit the higher
priority so it can run, release the mutex, and unblock the high-priority task.

Important comparison:

```text
Mutex: ownership + priority inheritance.
Binary semaphore: signal/event, no ownership inheritance.
```

## Direct-to-Task Notifications

A direct-to-task notification is a lightweight signal sent directly to one task.
It can often replace a binary semaphore when there is exactly one receiver.

Use it when:

```text
ISR wakes one known task.
Task A signals Task B.
No separate queue object or broadcast behavior is needed.
```

Common receive pattern:

```c
ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
```

Common ISR send pattern:

```c
vTaskNotifyGiveFromISR(task_handle, &higher_priority_task_woken);
portYIELD_FROM_ISR(higher_priority_task_woken);
```

Compare with binary semaphore:

| Need | Prefer |
| --- | --- |
| Wake one known task | Task notification |
| Signal without naming the receiver directly | Binary semaphore |
| Count repeated events for one task | Task notification with counting behavior |
| Send structured data | Queue |

Board exercise:

```text
Replace the button EXTI -> binary semaphore -> button task handoff with
button EXTI -> direct task notification -> button task.
```

Keep the event queue after the button task, because the button task still sends
a structured `APP_EVENT_BUTTON` message to the event processor.

This primitive was already practiced in the stack-health logging path:

```text
HealthTask -> xTaskNotifyGive()
LogTask    -> ulTaskNotifyTake()
```

## Software Timers

FreeRTOS software timers run callbacks from the timer service task. They are not
hardware timer interrupts.

Use software timers for:

```text
debounce windows
timeouts
delayed actions
periodic housekeeping that does not need its own task
```

Do not put long or blocking work in a timer callback. A slow callback delays
other software timers because they share the same timer service task.

Useful APIs:

```c
xTimerCreate()
xTimerStart()
xTimerStop()
xTimerReset()
xTimerChangePeriod()
```

Timer types:

```text
one-shot:    fires once, then stops
auto-reload: fires repeatedly at its period
```

Board exercise:

```text
Use a one-shot software timer for button debounce.
```

Expected flow:

```text
Button EXTI ISR
  -> signal button task
Button task
  -> if debounce timer is not active, accept press and start timer
Debounce timer callback
  -> marks the debounce window as open again
```

Key comparison:

```text
Periodic task: owns a loop and stack, good for regular work.
Software timer: timer service task calls a short callback, good for timeouts
and delayed signals.
```

Completed button debounce exercise:

```text
Button EXTI ISR
  -> if debounce window is open, notify button task
Button task
  -> close debounce window
  -> start one-shot software timer
  -> send structured button event to queue
Debounce timer callback
  -> reopen debounce window
```

The ISR must not call `xTimerStart()`. That is a task-context API. If a timer
command truly needs to be sent from an ISR, use `xTimerStartFromISR()` or another
matching `...FromISR()` timer API. For this debounce design, starting the timer
from the awakened button task keeps the ISR smaller and easier to reason about.

## ISR-Safe APIs

Interrupt handlers should do the smallest bounded amount of work possible:
capture the event, hand it to task context, request a context switch if needed,
and return.

Use an API ending in `FromISR` when calling FreeRTOS from an ISR:

| Need | Task-context API | ISR-context API |
| --- | --- | --- |
| Send queue item | `xQueueSend()` | `xQueueSendFromISR()` |
| Receive queue item | `xQueueReceive()` | `xQueueReceiveFromISR()` |
| Give semaphore | `xSemaphoreGive()` | `xSemaphoreGiveFromISR()` |
| Wake one known task | `xTaskNotifyGive()` | `vTaskNotifyGiveFromISR()` |
| Send notification value/bits | `xTaskNotify()` | `xTaskNotifyFromISR()` |
| Send stream bytes | `xStreamBufferSend()` | `xStreamBufferSendFromISR()` |
| Start software timer | `xTimerStart()` | `xTimerStartFromISR()` |
| Stop software timer | `xTimerStop()` | `xTimerStopFromISR()` |

Typical Cortex-M ISR handoff:

```c
void HAL_GPIO_EXTI_Callback(uint16_t gpio_pin)
{
    BaseType_t higher_priority_task_woken = pdFALSE;

    if (gpio_pin == GPIO_PIN_11) {
        vTaskNotifyGiveFromISR(ButtonTaskHandle,
                               &higher_priority_task_woken);
        portYIELD_FROM_ISR(higher_priority_task_woken);
    }
}
```

Rules:

- Never block inside an ISR. `FromISR` APIs do not wait.
- Do not call ordinary task-context APIs from an ISR.
- Pass a `BaseType_t` wake flag to the `FromISR` call when supported.
- Call `portYIELD_FROM_ISR()` after the handoff so an unblocked higher-priority
  task can run immediately after interrupt exit.
- On this STM32F746G-DISCO project, only ISRs with logical NVIC priorities
  `5..15` may call FreeRTOS APIs. Priorities `0..4` are too urgent.
- Keep formatting, UART transmission, sensor access, and long processing in
  tasks, not ISRs.

Current board example:

```text
PI11 EXTI interrupt
  -> vTaskNotifyGiveFromISR()
ButtonTask
  -> ulTaskNotifyTake()
  -> debounce and queue structured event
```

Constraints:

- Use `xQueueCreate()`.
- Use `xQueueSend()` in the producer.
- Use `xQueueReceive()` with `portMAX_DELAY` in the consumer.
- Check queue creation with `configASSERT()`.
- Do not share the sample struct as a writable global.
- Keep the old button/heartbeat code only if it does not distract from the
  queue exercise.

## Queue Sizing and Backpressure

A queue is not just a pipe. It is also a small memory buffer and a pressure
point between producer and consumer timing.

When the producer is faster than the consumer, one of these policies must be
chosen deliberately:

| Policy | Send behavior | Product meaning |
| --- | --- | --- |
| Block producer | `xQueueSend(..., timeout)` waits | Preserve every item, but producer timing can slip. |
| Drop newest | `xQueueSend(..., 0)` fails and producer counts a drop | Keep old backlog; newest data may be lost. |
| Drop oldest | receive/discard one item, then send newest | Keep freshest state; history is lost. |
| Overwrite | `xQueueOverwrite()` on queue length 1 | Keep only latest state; good for gauges, not logs. |

For telemetry, preserving every raw sample is not always necessary. A dashboard
often wants the latest state, while a data logger may need every sample. Those
are different requirements and may need different queues.

Backpressure exercise:

```text
Make the temperature producer faster than the consumer and observe what happens.
Then choose and implement a queue-full policy.
```

Suggested board exercise:

1. Keep the temperature sensor task producing every 100 ms.
2. Intentionally slow the processing or UART logging path.
3. Use `xQueueSend(..., 0)` for one path and count failed sends.
4. Expose debugger-visible counters:
   - samples produced
   - samples processed
   - samples dropped
   - max observed queue depth
5. Print a one-second UART summary that includes the drop counter.

Useful APIs:

- `uxQueueMessagesWaiting(queue)` tells how many items are currently queued.
- `uxQueueSpacesAvailable(queue)` tells remaining capacity.
- `xQueueSend(queue, &item, 0)` tries once and returns immediately.
- `xQueueOverwrite(queue, &item)` is only appropriate for queues of length 1.

Expected lesson:

```text
Queue length is a design choice, not a magic safety net. If the consumer is
slower for long enough, every finite queue eventually fills. The product must
define whether to block, drop, overwrite, or degrade behavior.
```

## Binary Semaphores, Counting Semaphores, and Mutexes

These three primitives look similar in code because they all use the FreeRTOS
queue machinery underneath, but they mean different things in a design.

Use a binary semaphore for a one-bit event:

```text
An ISR says "UART RX has data".
A button interrupt says "wake the input task".
A DMA completion interrupt says "buffer is ready".
```

A binary semaphore answers: did an event happen? It does not protect ownership
of a resource.

Use a counting semaphore for a count of identical resources or repeated events:

```text
Three buffers are available.
Five completed ADC blocks are waiting.
N identical slots can be consumed.
```

A counting semaphore answers: how many units are available?

Use a mutex for exclusive ownership of one shared resource:

```text
Only one task may use a shared I2C bus at a time.
Only one task may update a shared display state at a time.
Only one task may write a shared non-thread-safe library at a time.
```

A mutex answers: who owns this resource right now? Mutexes also enable priority
inheritance, which is why they are different from binary semaphores.

Quick rule:

| Need | Primitive |
| --- | --- |
| Event happened | Binary semaphore or task notification |
| N identical things available | Counting semaphore |
| Exclusive access to shared resource | Mutex |

Common misuse:

- Do not use a mutex for ISR-to-task signaling. ISRs must not take mutexes.
- Do not use a binary semaphore to protect a shared resource when priority
  inheritance matters.
- Do not use a counting semaphore to move data. Use a queue when data itself
  must cross a task boundary.
- Do not hold a mutex while doing long blocking work unless the whole resource
  really must stay owned for that duration.

Product exercise:

```text
Map binary semaphore, counting semaphore, and mutex to real places in the
Telemetry Dashboard design. Then implement one small mutex-protected shared
resource experiment.
```

Suggested board exercise:

1. Keep `LogTask` as the only task that normally writes UART.
2. Add a deliberate experiment where `HealthTask` and `ProcessingTask` both call
   a shared helper that writes a short UART line.
3. First run without a mutex and observe why shared direct printing is a bad
   ownership model.
4. Add a UART mutex around the helper and verify lines no longer interleave.
5. Then explain why the owner-task model is still better than letting every task
   take the UART mutex in the real product.

Expected lesson:

```text
Mutexes can make shared access safer, but they do not automatically make the
architecture clean. Prefer owner tasks for complex peripherals; use mutexes
when shared ownership is genuinely simpler and bounded.
```

## Heap Implementations

FreeRTOS kernel objects created dynamically need memory:

```text
tasks
task stacks
queues
semaphores
mutexes
stream buffers
message buffers
software timers
```

Dynamic creation APIs such as `xTaskCreate()`, `xQueueCreate()`, and
`xTimerCreate()` ultimately allocate from the FreeRTOS heap. The application
selects one heap implementation by compiling one `portable/MemMang/heap_*.c`
file.

Comparison:

| Implementation | Allocate | Free | Coalesces adjacent free blocks | Typical use |
| --- | --- | --- | --- | --- |
| `heap_1.c` | Yes | No | Not applicable | Small fixed systems that create everything once before scheduling. |
| `heap_2.c` | Yes | Yes | No | Legacy option; can fragment more easily. Rarely the best new choice. |
| `heap_3.c` | Yes | Yes | Depends on C library | Wraps standard `malloc()` and `free()`. Needs careful library and locking review. |
| `heap_4.c` | Yes | Yes | Yes | Good general-purpose default for one contiguous RAM region. |
| `heap_5.c` | Yes | Yes | Yes | Like `heap_4`, but supports multiple separate RAM regions. |

This STM32F746G-DISCO project currently uses:

```make
$(FREERTOS_KERNEL_PATH)/portable/MemMang/heap_4.c
```

and configures:

```c
#define configTOTAL_HEAP_SIZE ((size_t)(64 * 1024))
```

Why `heap_4.c` is reasonable during learning:

- Tasks and RTOS objects are currently created dynamically.
- It allows freeing memory if later exercises need that.
- Adjacent free blocks are merged, reducing fragmentation risk.
- The board currently uses one simple FreeRTOS heap region.

Production direction for a fixed telemetry product:

```text
Create known tasks and kernel objects during startup.
Avoid casual runtime allocation after the scheduler starts.
Measure remaining heap.
Consider static allocation for critical long-lived objects.
Fail loudly if allocation fails.
```

Useful APIs:

```c
pvPortMalloc()
vPortFree()
xPortGetFreeHeapSize()
xPortGetMinimumEverFreeHeapSize()
```

Current failure hook:

```c
void vApplicationMallocFailedHook(void)
{
    stop_in_debugger();
}
```

Heap exercise:

1. List every dynamically created object in `freertos_bringup`.
2. Record free heap after startup with `xPortGetFreeHeapSize()`.
3. Record the minimum-ever free heap with `xPortGetMinimumEverFreeHeapSize()`.
4. Explain whether runtime creation is needed in the telemetry product.
5. Later, deliberately force an allocation failure and observe the hook.

## Stack Overflow Checking and Malloc Failure Hooks

Memory failures should stop in an obvious, inspectable place during bring-up.
Silent continuation after stack corruption or allocation failure makes the
later symptom misleading.

Current configuration:

```c
#define configCHECK_FOR_STACK_OVERFLOW 2
#define configUSE_MALLOC_FAILED_HOOK   1
```

Current hook behavior:

```c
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
```

`configCHECK_FOR_STACK_OVERFLOW == 2` asks FreeRTOS to check more than the
current stack pointer boundary. It also checks whether the known fill pattern at
the end of a task stack has been overwritten when the kernel performs its stack
check. This catches many stack overflows, but it is not a substitute for
measuring stack margins.

Useful stack-margin API:

```c
uxTaskGetStackHighWaterMark(task_handle)
```

The result is the minimum number of unused stack words observed since the task
started. A small value means the stack came close to exhaustion.

Failure policy for the telemetry product:

```text
Debug build:
  disable interrupts
  stop in a debugger-visible loop
  preserve task handle, task name, file, line, and failure reason

Production direction:
  preserve a compact fault record if possible
  move outputs to a known safe state
  reset through watchdog or system reset policy
  report the previous fault after reboot
```

Controlled lab experiments:

1. Reduce one task stack size until `vApplicationStackOverflowHook()` is hit.
2. Add a deliberately large local array inside an experiment-only task.
3. Request an allocation larger than available heap and observe
   `vApplicationMallocFailedHook()`.
4. Restore the working configuration after each experiment.
5. Record what the debugger shows and how UART/LED behavior changes.

Important distinction:

```text
Stack high-water mark: early warning and sizing evidence.
Stack overflow hook: last-resort detection after the boundary was crossed.
Malloc failure hook: allocation request could not be satisfied.
configASSERT: violated programming assumption or invalid API usage.
```

## Debug Findings

- 2026-05-16: STM32F746G-DISCO `freertos_bringup` built and flashed
  successfully.
- Observed hardware behavior: green board LED toggles, matching the LD1 periodic
  task expectation.
- `g_alive_counter` debugger watch not yet checked.
- First image size: about 10 KiB flash and 73 KiB RAM, with RAM dominated by the
  initial 64 KiB FreeRTOS heap.
- 2026-05-16: three-task exercise builds successfully. Image size is about
  10.6 KiB flash and 72.6 KiB RAM.
