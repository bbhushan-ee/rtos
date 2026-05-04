# RTOS Mental Model

This note captures the first RTOS concepts: tasks, threads, context switches,
scheduler behavior, priorities, and blocking.

## From Superloop to Tasks

In bare-metal code, a simple application often starts as one large loop:

```c
int main(void)
{
    while (1) {
        read_sensor();
        update_display();
        handle_uart();
        blink_led();
    }
}
```

This works for small systems, but timing and ownership can become messy as more
features arrive.

An RTOS lets you split independent activities into tasks:

```c
void SensorTask(void *arg)
{
    while (1) {
        read_sensor();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void DisplayTask(void *arg)
{
    while (1) {
        update_display();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void UartTask(void *arg)
{
    while (1) {
        handle_uart();
    }
}

void LedTask(void *arg)
{
    while (1) {
        toggle_led();
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
```

Each task has:

- Its own stack.
- Its own priority.
- Its own state.
- Its own loop or entry function.

## Tasks vs Threads

In many embedded RTOS discussions, task and thread mean nearly the same thing:

```text
FreeRTOS usually says task.
Zephyr usually says thread.
Both mean an independently scheduled execution context.
```

In this roadmap, use this practical definition:

```text
Task/thread = a schedulable function with its own stack and execution state.
```

Example FreeRTOS task:

```c
void LedTask(void *arg)
{
    while (1) {
        toggle_led();
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
```

Example Zephyr thread:

```c
void led_thread(void *a, void *b, void *c)
{
    while (1) {
        toggle_led();
        k_sleep(K_MSEC(500));
    }
}
```

They look different because the APIs are different, but the idea is the same:

```text
The scheduler can pause this execution context and later resume it.
```

The important difference is mostly terminology and ecosystem:

```text
FreeRTOS task:
  Created with xTaskCreate().
  Usually described as a task.
  Owns a stack allocated by FreeRTOS or provided statically.

Zephyr thread:
  Created with k_thread_create() or K_THREAD_DEFINE().
  Usually described as a thread.
  Owns a stack defined with Zephyr stack macros.
```

Do not confuse an RTOS thread with a desktop OS process. On a small MCU, tasks
and threads usually share the same address space. If one task corrupts memory,
it can damage another task or the kernel.

Key point:

```text
Tasks and threads are separate flows of execution, not separate programs.
```

The main shift is:

```text
Bare metal: What do I check next?
RTOS:       What task should wait for what event?
```

## Scheduler Basics

On a single-core MCU, only one task runs at a time. The RTOS switches between
tasks quickly enough that the system feels concurrent.

Common task states:

```text
Running   -> currently executing on the CPU
Ready     -> able to run, waiting for CPU time
Blocked   -> waiting for time, an event, or a resource
Suspended -> manually paused
```

## Scheduler States

The scheduler does not choose from all tasks. It chooses from tasks that are
Ready.

The most important states are:

```text
Running:
  The task currently owns the CPU.

Ready:
  The task can run, but another task is currently using the CPU.

Blocked:
  The task is waiting for time, data, a signal, or a resource.

Suspended:
  The task has been manually removed from normal scheduling.
```

Only one task can be Running on a single-core MCU. Many tasks can be Ready,
Blocked, or Suspended.

Typical state transitions:

```text
Ready -> Running
  Scheduler chooses this task.

Running -> Ready
  A higher-priority task preempts it, or it yields while still able to run.

Running -> Blocked
  The task calls a delay, waits on a queue, waits on a semaphore, or waits for a
  notification.

Blocked -> Ready
  The delay expires, data arrives, a semaphore is given, or a notification is
  received.

Ready/Blocked/Running -> Suspended
  Code explicitly suspends the task.

Suspended -> Ready
  Code explicitly resumes the task.
```

Example:

```text
SensorTask calls vTaskDelayUntil().
SensorTask moves from Running to Blocked.

LoggerTask is Ready.
Scheduler runs LoggerTask.

The next sensor period arrives.
SensorTask moves from Blocked to Ready.

If SensorTask has higher priority than LoggerTask,
SensorTask becomes Running again.
```

State exercise:

```text
LedTask is sleeping for 500 ms.
UartTask is waiting on a queue.
LoggerTask is Ready.
LoggerTask is currently using the CPU.
```

Answer these before moving on:

- Which task is Running?
- Which task is Ready?
- Which tasks are Blocked?
- What event could move `UartTask` from Blocked to Ready?
- What event could move `LedTask` from Blocked to Ready?

In a preemptive RTOS, the usual scheduling rule is:

```text
Run the highest-priority task that is Ready.
```

Example:

```text
Task A: priority 3
Task B: priority 2
Task C: priority 1
```

If all three tasks are Ready, Task A runs. If Task A blocks, Task B runs. If an
interrupt wakes Task A again, Task A can preempt Task B.

That is the heart of preemptive scheduling:

```text
Priority decides who runs.
Task state decides who is eligible to run.
```

## Context Switches

A context switch is the act of stopping one task and resuming another task.

The CPU has only one active register set, so the RTOS must preserve the old
task's CPU state before another task can run.

Think of a task as a paused function call tree plus saved CPU registers. When
the scheduler switches away from that task, it must leave enough information
behind to continue later from the exact instruction where the task stopped.

During a context switch, the RTOS typically:

1. Saves the current task's CPU registers onto that task's stack.
2. Stores the current stack pointer in that task's control block.
3. Chooses the next Ready task.
4. Loads the next task's saved stack pointer.
5. Restores that task's CPU registers.
6. Returns execution as if the next task had never stopped.

Simplified picture:

```text
Task A running
  |
  v
save Task A context on Task A stack
  |
  v
select Task B
  |
  v
restore Task B context from Task B stack
  |
  v
Task B running
```

This is why each task needs its own stack. The stack holds function calls, local
variables, and the saved CPU context when the task is not running.

On Cortex-M FreeRTOS ports, context switching is commonly tied to `PendSV`.
The kernel pends the `PendSV` exception when a switch is needed, then the
`PendSV_Handler` performs the low-level save and restore work.

Context switches are powerful but not free. They cost CPU cycles and stack
space, so good RTOS design avoids unnecessary wakeups and excessive task
fragmentation.

Common reasons a context switch happens:

- A running task blocks on a delay, queue, semaphore, mutex, or notification.
- A higher-priority task becomes Ready.
- A task calls `taskYIELD()`.
- A tick interrupt causes time slicing between equal-priority Ready tasks.
- An ISR wakes a task and requests a switch before returning to thread mode.

Example flow:

```text
ParserTask is blocked on a queue.
LoggerTask is running.
UART ISR receives a byte.
ISR sends data to the queue.
ParserTask becomes Ready.
ParserTask has higher priority than LoggerTask.
RTOS switches from LoggerTask to ParserTask.
```

The important point is that `LoggerTask` does not restart later. It resumes
from the instruction where it was interrupted or switched out.

Context switch exercise:

```text
Task A: priority 2, currently Running
Task B: priority 3, Blocked on a queue
Task C: priority 1, Ready

An ISR sends an item to Task B's queue.
```

Answer these before moving on:

- Which task becomes Ready?
- Which task should run after the ISR returns?
- Which task's context must be saved?
- Does the resumed task start from the beginning of its function or from where
  it previously stopped?

## Preemptive vs Cooperative Scheduling

In preemptive scheduling, the RTOS can switch away from the current task when a
higher-priority task becomes Ready.

Example:

```text
Low-priority LoggerTask is running.
UART interrupt receives data.
Interrupt wakes high-priority ParserTask.
Scheduler switches to ParserTask immediately after the interrupt.
```

Preemptive scheduling is the common FreeRTOS configuration:

```c
#define configUSE_PREEMPTION 1
```

It is useful when urgent work should run quickly, even if a lower-priority task
was already executing.

In cooperative scheduling, the RTOS does not forcibly switch tasks just because
a higher-priority task became Ready. The running task must give up the CPU by
blocking, yielding, or returning into the scheduler.

Example cooperative handoff:

```c
void WorkerTask(void *arg)
{
    while (1) {
        do_some_work();
        taskYIELD();
    }
}
```

Cooperative scheduling can be simpler to reason about in small systems, but it
depends heavily on every task behaving well. A task that never blocks or yields
can prevent other tasks from running.

Comparison:

```text
Preemptive:
  Higher-priority Ready task can interrupt lower-priority task execution.

Cooperative:
  Running task keeps CPU until it blocks, yields, or otherwise enters scheduler.
```

Most production MCU RTOS designs use preemption, then control shared data with
mutexes, queues, critical sections, and careful interrupt priority rules.

Equal-priority tasks are a separate detail from preemptive vs cooperative
scheduling.

If two Ready tasks have the same priority, the RTOS does not treat one as more
urgent than the other. What happens next depends on the kernel configuration:

```text
Preemption enabled, time slicing enabled:
  Equal-priority Ready tasks can share CPU time in round-robin style.

Preemption enabled, time slicing disabled:
  The currently Running task usually keeps the CPU until it blocks or yields.

Cooperative scheduling:
  The currently Running task keeps the CPU until it blocks, yields, or otherwise
  enters the scheduler.
```

So equal priority does not automatically mean cooperative scheduling. It means
there is no priority reason to preempt one task for the other.

If two equal-priority tasks are Ready and one calls `taskYIELD()`, the scheduler
can choose the other equal-priority task:

```text
Task1: priority 2, Running
Task2: priority 2, Ready

Task1 calls taskYIELD().
Task1 moves Running -> Ready.
Scheduler chooses another highest-priority Ready task.
Task2 moves Ready -> Running.
Task1 stays Ready.
```

Task1 gets CPU time again when Task2 blocks, yields, delays, exits, or when
equal-priority time slicing rotates execution back to Task1.

A yield is also different from blocking.

If a high-priority task calls `taskYIELD()` while a lower-priority task is
Ready, the scheduler still chooses the highest-priority Ready task. Since the
yielding task is still Ready, it may be selected again immediately:

```text
HighTask: priority 3, Running
LowTask:  priority 1, Ready

HighTask calls taskYIELD().
HighTask moves Running -> Ready.
Scheduler looks for highest-priority Ready task.
HighTask is still the highest-priority Ready task.
HighTask runs again.
LowTask stays Ready.
```

For the lower-priority task to run, the higher-priority task must stop being
Ready:

```text
HighTask calls vTaskDelay().
HighTask waits on a queue or semaphore.
HighTask waits for a notification.
HighTask is suspended.
HighTask lowers its own priority.
HighTask exits or is deleted.
```

Then the high-priority task becomes Blocked, Suspended, or otherwise no longer
the highest-priority Ready task. The lower-priority task can run until the
higher-priority task becomes Ready again.

In a preemptive scheduler, when the high-priority task becomes Ready again, it
can take control back immediately. In a cooperative scheduler, it takes control
after the currently Running task blocks, yields, or otherwise enters the
scheduler.

Common scheduling policy names:

| Policy | Basic idea | Common use |
| --- | --- | --- |
| Fixed-priority preemptive | Always run the highest-priority Ready task; higher priority can interrupt lower priority. | Most small MCU RTOS designs, including common FreeRTOS setups. |
| Fixed-priority cooperative | Priorities still matter, but the Running task must block or yield before another task runs. | Small systems that want explicit switch points. |
| Round-robin / time slicing | Equal-priority Ready tasks take turns, usually on each tick. | Sharing CPU between peer tasks. |
| FIFO / first-come first-served | Run tasks in arrival order until they finish, block, or yield. | Simple batch-style scheduling, less common for RTOS task design. |
| Shortest job first | Run the task expected to finish soonest. | Throughput-focused systems, not typical for MCU RTOS kernels. |
| Rate monotonic | Shorter-period periodic tasks get higher priority. | Real-time periodic task analysis. |
| Deadline monotonic | Shorter-deadline tasks get higher priority. | Real-time systems where deadline differs from period. |
| Earliest deadline first | Dynamically run the Ready task with the nearest deadline. | Real-time schedulers with dynamic priorities. |
| Least laxity first | Run the task with the least slack before missing its deadline. | Real-time theory; harder to implement predictably. |
| Multilevel queue | Put tasks into separate priority/classes of queues. | General-purpose OS schedulers. |
| Multilevel feedback queue | Move tasks between queues based on behavior. | Interactive general-purpose OS schedulers. |
| Fair-share / proportional-share | Divide CPU according to weights or shares. | Desktop/server OS scheduling. |
| Cyclic executive / time-triggered | Run a fixed table of work at fixed times. | Safety-critical or very deterministic embedded systems. |

Out of that list, normal single-core FreeRTOS directly uses these ideas:

| Policy idea | Used in FreeRTOS? | Notes |
| --- | --- | --- |
| Fixed-priority preemptive | Yes | Common/default style when `configUSE_PREEMPTION` is `1`. |
| Fixed-priority cooperative | Yes | Available when `configUSE_PREEMPTION` is `0`. |
| Round-robin / time slicing | Yes | Applies among equal-priority Ready tasks when time slicing is enabled. |
| Rate monotonic | Not automatic | You can manually assign priorities using rate-monotonic thinking. The kernel does not enforce it. |
| Deadline monotonic | Not automatic | You can manually assign priorities based on deadlines. The kernel does not enforce it. |
| FIFO / first-come first-served | Limited | Ready lists preserve ordering details, but FreeRTOS is not mainly a FIFO scheduler. Priority still dominates. |
| EDF / least laxity / fair-share / feedback queues | No | These are not standard FreeRTOS scheduling policies. |
| Cyclic executive / time-triggered | Not the task scheduler | You can build time-triggered application logic on top of timers or delays. |

In fixed-priority scheduling, fixed does not mean all tasks have the same
priority. It means each task has an assigned priority, and the scheduler does
not dynamically calculate a new priority every time it runs.

Example:

```text
ParserTask: priority 3
SensorTask: priority 2
LoggerTask: priority 1
IdleTask:   priority 0
```

Those priorities are fixed unless the application explicitly changes them, for
example with `vTaskPrioritySet()`, or unless the kernel temporarily boosts a
priority for a feature such as mutex priority inheritance.

Fixed-priority preemptive scheduling means:

```text
Run the highest-priority Ready task.
If a higher-priority task becomes Ready, interrupt the lower-priority Running
task and switch to the higher-priority task.
```

Fixed-priority preemptive and fixed-priority cooperative both use task
priorities. The difference is when the scheduler is allowed to switch:

```text
Preemptive:
  A higher-priority task becoming Ready can force an immediate switch.

Cooperative:
  A higher-priority task becoming Ready waits until the Running task blocks,
  yields, or otherwise enters the scheduler.
```

If a task in a preemptive system blocks or yields, that specific switch is
voluntary and may look like cooperative scheduling. The system is still
preemptive because a higher-priority task can also take over without waiting
for the Running task to cooperate.

Example difference:

```text
LowTask is Running.
HighTask is Blocked.
An ISR wakes HighTask.

Preemptive:
  HighTask can run immediately after the ISR.

Cooperative:
  LowTask keeps running until it blocks or calls taskYIELD().
```

Common FreeRTOS scheduling macro combinations:

| Scheduling behavior | `configUSE_PREEMPTION` | `configUSE_TIME_SLICING` | Meaning |
| --- | --- | --- | --- |
| Preemptive with time slicing | `1` | `1` | Highest-priority Ready task runs. Equal-priority Ready tasks rotate on tick interrupts. |
| Preemptive without time slicing | `1` | `0` | Higher-priority Ready tasks still preempt lower-priority tasks. Equal-priority tasks do not rotate just because of the tick. |
| Cooperative | `0` | Any value | Running task keeps CPU until it blocks, yields, or enters the scheduler. Time slicing is not used. |

Related scheduling macros:

| Macro | Effect |
| --- | --- |
| `configTICK_RATE_HZ` | Sets tick frequency. With time slicing, the tick period is also the normal time-slice length. |
| `configMAX_PRIORITIES` | Sets how many task priority levels exist. Priority `0` is the lowest priority. |
| `configIDLE_SHOULD_YIELD` | Controls whether the Idle task yields to other Ready application tasks at idle priority. |
| `configUSE_TICKLESS_IDLE` | Stops periodic ticks during long idle windows to save power. This affects tick behavior, not the basic priority rule. |
| `configUSE_PORT_OPTIMISED_TASK_SELECTION` | Changes how the kernel finds the highest-priority Ready task. It is an implementation optimization, not a different scheduling policy. |

Set the scheduling mode in `FreeRTOSConfig.h`:

```c
/* Preemptive scheduling: common production setting. */
#define configUSE_PREEMPTION    1
#define configUSE_TIME_SLICING  1
```

```c
/* Preemptive scheduling without tick-based rotation between equal priorities. */
#define configUSE_PREEMPTION    1
#define configUSE_TIME_SLICING  0
```

```c
/* Cooperative scheduling. */
#define configUSE_PREEMPTION    0
#define configUSE_TIME_SLICING  0
```

When `configUSE_PREEMPTION` is `0`, FreeRTOS uses cooperative scheduling. In
that mode, `configUSE_TIME_SLICING` does not provide normal tick-based time
slicing because tasks are not preempted by the tick.

Round-robin scheduling means equal-priority Ready tasks take turns.

In FreeRTOS, round-robin behavior is controlled by time slicing:

```c
#define configUSE_PREEMPTION    1
#define configUSE_TIME_SLICING  1
```

Example:

```text
TaskA: priority 2, Ready
TaskB: priority 2, Ready
TaskC: priority 2, Ready
```

With time slicing enabled, the scheduler can rotate them on tick interrupts:

```text
Tick 1: TaskA Running
Tick 2: TaskB Running
Tick 3: TaskC Running
Tick 4: TaskA Running again
```

This rotation happens only among tasks at the same priority. If a higher-priority
task becomes Ready, it still wins:

```text
TaskA: priority 2, Running
TaskB: priority 2, Ready
HighTask: priority 4, becomes Ready

Scheduler runs HighTask, not TaskB.
```

Preemptive vs cooperative exercise:

```text
Write two pseudocode task loops:

1. A loop that depends on preemption.
2. A loop that cooperatively calls taskYIELD().
```

Use these questions to check the design:

- In the preemptive loop, what event makes the higher-priority task Ready?
- In the cooperative loop, where does the running task voluntarily give up the
  CPU?
- What would go wrong if the cooperative task never blocked or yielded?
- Which loop is safer for urgent interrupt-driven work?

## Blocking, Polling, Yielding, and Sleeping

Blocking means a task cannot continue until something happens.

Examples:

```c
vTaskDelay(pdMS_TO_TICKS(100));
```

The task blocks for 100 ms.

```c
xQueueReceive(queue, &msg, portMAX_DELAY);
```

The task blocks until a message arrives.

```c
xSemaphoreTake(spi_mutex, portMAX_DELAY);
```

The task blocks until it gets the mutex.

Good RTOS code spends a lot of time blocked. That is healthy because it allows
other tasks to run.

Polling means repeatedly checking whether something is ready.

Avoid busy-waiting:

```c
while (!button_pressed) {
}
```

This loop keeps the task Running or Ready while doing no useful work. If the
task has high priority, it can starve lower-priority tasks.

Prefer event-based waiting:

```c
xSemaphoreTake(button_sem, portMAX_DELAY);
```

With the event-based version, the task sleeps until the button ISR or another
task wakes it.

Yielding means the task voluntarily asks the scheduler to pick another Ready
task:

```c
taskYIELD();
```

Yielding does not block. The yielding task remains Ready. If it is still the
highest-priority Ready task, it may run again immediately.

Sleeping is a time-based block:

```c
vTaskDelay(pdMS_TO_TICKS(10));
```

The task moves from Running to Blocked until the delay expires. After the delay,
it moves back to Ready and can run when the scheduler selects it.

Practical comparison:

| Behavior | Task state after call/check | CPU impact | Typical use |
| --- | --- | --- | --- |
| Polling | Usually stays Running or Ready | Can waste CPU | Very short hardware waits, simple bare-metal loops |
| Yielding | Ready | Lets equal-priority peers run, but does not wait for an event | Cooperative switch points |
| Sleeping | Blocked until time expires | Frees CPU until delay expires | Time delays, pacing, retries |
| Blocking on event | Blocked until event/resource arrives | Frees CPU until useful work exists | Queues, semaphores, notifications, mutexes |

Busy-wait rewrite exercise:

```c
while (!rx_ready) {
}

read_uart_byte();
```

Better event-based shape:

```c
for (;;) {
    xSemaphoreTake(uart_rx_sem, portMAX_DELAY);
    read_uart_byte();
}
```

The ISR or driver gives `uart_rx_sem` when data arrives. The task uses no CPU
while waiting.

## Priority Design

Use priority to represent runtime urgency, not human importance.

Example priority layout:

```text
Motor control task      high priority
Sensor sampling task    medium priority
Logging task            low priority
LED blink task          very low priority
```

Logging may be important, but it usually should not delay motor control.

Common beginner mistake:

```text
Give everything high priority.
```

Then priority stops carrying useful information.

Another mistake:

```text
High-priority task never blocks.
```

That can starve lower-priority tasks.

Bad CPU-hogging task:

```c
void HighTask(void *arg)
{
    while (1) {
        do_work();
    }
}
```

Better time-based task:

```c
void HighTask(void *arg)
{
    while (1) {
        do_work();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
```

Often better event-based task:

```c
void HighTask(void *arg)
{
    while (1) {
        xQueueReceive(work_queue, &msg, portMAX_DELAY);
        process_msg(&msg);
    }
}
```

Priority assignment exercise:

```text
Assign priorities to LED, UART parser, sensor sampling, logging, and watchdog
tasks, then justify each priority.
```

One reasonable starting point:

| Task | Example priority | Why |
| --- | --- | --- |
| UART parser | 4 | Handles incoming data before buffers overflow. Should wake on RX event, process quickly, then block again. |
| Watchdog / health monitor | 3 | Must run often enough to detect stalled tasks and refresh the watchdog safely. |
| Sensor sampling | 2 | Periodic timing matters, but it usually tolerates small jitter better than urgent input handling. |
| Logging | 1 | Important for debugging, but should not delay runtime-critical work. |
| LED blink | 1 or 0 | Human-visible status is low urgency and can tolerate jitter. |

This table is not universal. Priority depends on the product:

- If sensor sampling drives a control loop, it may need to be above UART.
- If UART input is slow and buffered by DMA, the parser can be lower.
- If logging writes to slow flash or UART, keep it low and make it queue-based.
- If the watchdog task only checks health flags, it should run briefly and then
  sleep.

Design rules:

- Put urgent, bounded work at higher priority.
- Keep long or slow work at lower priority.
- Make high-priority tasks block on events instead of spinning.
- Do not use priority to express "this feature is important to humans."
- Use queues, semaphores, and notifications so tasks wake only when useful work
  exists.

## Critical Sections and Interrupt Masking

A critical section is a small piece of code that must not be interrupted by
another task or ISR that touches the same data.

Example shared counter:

```c
volatile uint32_t uart_rx_count;
```

The UART ISR increments it:

```c
void USART_IRQHandler(void)
{
    uart_rx_count++;
}
```

A task wants to read and clear it:

```c
uint32_t count = uart_rx_count;
uart_rx_count = 0;
```

That read-and-clear sequence is not safe if the ISR can run between the two
lines:

```text
Task reads uart_rx_count as 5.
ISR runs and increments uart_rx_count to 6.
Task writes uart_rx_count = 0.
The ISR increment is lost.
```

Protect only the smallest read-modify-write region:

```c
uint32_t count;

taskENTER_CRITICAL();
{
    count = uart_rx_count;
    uart_rx_count = 0;
}
taskEXIT_CRITICAL();

process_count(count);
```

Only the snapshot and clear belong inside the critical section. The later
processing must happen after interrupts are unmasked again.

Interrupt masking means temporarily preventing selected interrupts from running.
On Cortex-M FreeRTOS ports, critical sections typically use the CPU interrupt
masking mechanism so FreeRTOS-aware interrupts cannot interrupt the protected
region.

Keep critical sections short:

- Do not call slow drivers inside them.
- Do not wait on queues, semaphores, mutexes, or delays inside them.
- Do not print logs inside them.
- Do not protect an entire task loop when only one variable update needs
  protection.

Critical section exercise:

```c
/* Shared between task and ISR. */
volatile uint32_t pulse_count;

void TIM_IRQHandler(void)
{
    pulse_count++;
}

void PulseTask(void *arg)
{
    for (;;) {
        uint32_t snapshot;

        /* Mark the smallest critical section here. */
        snapshot = pulse_count;
        pulse_count = 0;

        calculate_rate(snapshot);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
```

Correct shape:

```c
taskENTER_CRITICAL();
snapshot = pulse_count;
pulse_count = 0;
taskEXIT_CRITICAL();
```

## Key Takeaways

```text
Only Ready tasks can run.
The scheduler chooses from Ready tasks.
The highest-priority Ready task usually wins.
Blocking is how a task gives the CPU back.
Context switching saves one task state and restores another.
Preemptive scheduling can switch when higher-priority work becomes Ready.
Cooperative scheduling depends on tasks yielding or blocking voluntarily.
Good RTOS design is mostly deciding where tasks should block.
```
