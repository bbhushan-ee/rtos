# Time and Periodic Tasks

This note covers RTOS ticks, relative delays, absolute periodic delays, and
basic jitter reasoning.

## Tick

Most small RTOS kernels keep time using a periodic interrupt called the tick.
In FreeRTOS this is usually driven by SysTick or another hardware timer.

Example tick rates:

```text
configTICK_RATE_HZ = 1000 -> 1 tick = 1 ms
configTICK_RATE_HZ = 250  -> 1 tick = 4 ms
configTICK_RATE_HZ = 100  -> 1 tick = 10 ms
```

The tick lets the kernel:

- Wake delayed tasks.
- Advance timeout counters.
- Decide when equal-priority tasks should time-slice, if time slicing is enabled.
- Maintain the software time base used by delay APIs.

The tick is not magic precision. A task can only become Ready on a tick boundary
unless another interrupt or event wakes it.

## Tick-Based vs Tickless Operation

In normal tick-based operation, the RTOS receives a periodic tick interrupt even
when the system is idle.

Example:

```text
configTICK_RATE_HZ = 1000

The kernel tick interrupt fires every 1 ms.
```

This is simple and predictable:

- Delayed tasks are checked at a regular interval.
- Timeouts advance at a regular interval.
- Equal-priority time slicing can happen on tick boundaries.
- The CPU wakes up frequently, even when no useful work is ready.

In tickless operation, the RTOS can suppress repeated tick interrupts when it
knows no task needs to wake soon.

FreeRTOS setting:

```c
#define configUSE_TICKLESS_IDLE 1
```

Example:

```text
No task needs to run for 100 ms.
The kernel programs a timer for the next expected wakeup.
The CPU sleeps instead of waking every tick.
```

Tickless idle is mainly a power-saving feature. It does not change the basic
scheduling rule:

```text
Run the highest-priority Ready task.
```

It changes how the kernel handles idle time:

```text
Tick-based:
  Wake on every tick, even during long idle periods.

Tickless:
  Skip unnecessary ticks during idle periods and wake when work is due.
```

Tradeoffs:

- Tick-based operation is easier to reason about and debug.
- Tickless operation can reduce power use.
- Tickless operation needs a reliable low-power timer and careful wakeup logic.
- External interrupts can still wake the CPU before the planned tickless sleep
  ends.

Tick duration exercise:

| Tick rate | Tick duration | Practical meaning |
| --- | --- | --- |
| 100 Hz | 10 ms | Good for coarse delays; poor for sub-10 ms timing. |
| 250 Hz | 4 ms | Better timing granularity with moderate tick overhead. |
| 1000 Hz | 1 ms | Common for responsive systems, but creates more tick interrupts. |

The tick period is a timing granularity, not a guarantee that a task runs
exactly at that instant. Higher-priority work, interrupt latency, and critical
sections can still delay a Ready task.

Very high tick rates are usually a bad way to get precise timing.

Examples:

| Tick duration | Tick rate | Meaning |
| --- | --- | --- |
| 0.1 ms | 10,000 Hz | 10,000 tick interrupts per second. Possible on some MCUs, but often wasteful. |
| 0.001 ms | 1,000,000 Hz | 1,000,000 tick interrupts per second. Usually impractical for an RTOS tick. |

A higher tick rate improves delay granularity, but it also increases interrupt
overhead, power use, and scheduler bookkeeping. It still does not guarantee
that a task runs exactly at that time.

For sub-millisecond timing, prefer hardware timers, PWM peripherals, capture
compare units, DMA, or a dedicated interrupt path. Use the RTOS tick for task
scheduling and coarse timeouts, not for precise waveform or microsecond timing.

## Converting Milliseconds to Ticks

FreeRTOS code should usually use `pdMS_TO_TICKS()` instead of manually dividing
by the tick period.

```c
vTaskDelay(pdMS_TO_TICKS(100));
```

This keeps code readable and lets the project change tick rate without hunting
through timing math.

## `vTaskDelay`

`vTaskDelay()` is a relative delay.

```c
void LedTask(void *arg)
{
    while (1) {
        toggle_led();
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
```

It means:

```text
Block this task for 500 ms from now.
```

This is fine for simple behavior such as LED blinking, retries, small waits, or
non-critical pacing.

But for periodic work, `vTaskDelay()` can drift because the delay starts after
the work finishes.

Example:

```text
Work takes 8 ms
vTaskDelay(100 ms)
Actual loop period is about 108 ms
```

If the work time changes, the period changes too.

## `vTaskDelayUntil`

`vTaskDelayUntil()` is an absolute periodic delay.

```c
void SensorTask(void *arg)
{
    TickType_t last_wake = xTaskGetTickCount();
    const TickType_t period = pdMS_TO_TICKS(100);

    while (1) {
        read_sensor();
        vTaskDelayUntil(&last_wake, period);
    }
}
```

It means:

```text
Wake me at the next scheduled 100 ms boundary.
```

The task period is measured from previous scheduled wake time, not from when the
task happens to finish its work.

If the task wakes at:

```text
0 ms, 100 ms, 200 ms, 300 ms
```

and the work takes 8 ms each time, the delay will be about 92 ms, not 100 ms.
That keeps the periodic schedule stable.

Use `vTaskDelayUntil()` for:

- Sensor sampling.
- Control loops.
- Periodic status messages.
- Regular health checks.
- Any task where the period matters more than a simple pause.

## Drift

Drift means the task slowly moves away from its intended schedule.

With `vTaskDelay()`:

```text
period = work time + delay time
```

With `vTaskDelayUntil()`:

```text
period = configured period, unless the task overruns
```

For a periodic task, this difference matters.

## Overrun

An overrun happens when the task takes longer than its intended period.

Example:

```text
Configured period: 100 ms
Task work time:    130 ms
```

The task has already missed the next release time by the time it calls
`vTaskDelayUntil()`. It may become Ready again immediately or after a very short
delay depending on the exact tick count.

An overrun usually means one of these is true:

- The task does too much work.
- The period is too aggressive.
- The task priority is too low for its deadline.
- Another task or interrupt is blocking the CPU too long.
- Shared resources are causing unexpected waiting.

## Jitter

Jitter is variation in when a task actually runs compared with when it was
expected to run.

Example:

```text
Expected wake times: 100 ms, 200 ms, 300 ms
Actual run times:    101 ms, 203 ms, 301 ms
Jitter:              +1 ms, +3 ms, +1 ms
```

Jitter can come from:

- Tick granularity.
- Higher-priority tasks.
- Long interrupt handlers.
- Critical sections that mask interrupts.
- Lock contention.
- Flash wait states, caches, DMA, or bus contention on more complex MCUs.

For early FreeRTOS labs, measure jitter by toggling a GPIO at task wake or by
logging timestamps if the logging path is lightweight enough.

## Choosing the API

Use `vTaskDelay()` when the code wants a simple pause:

```c
retry_connection();
vTaskDelay(pdMS_TO_TICKS(1000));
```

Use `vTaskDelayUntil()` when the code wants a stable period:

```c
TickType_t last_wake = xTaskGetTickCount();

while (1) {
    sample_adc();
    vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(10));
}
```

## Mental Model

```text
vTaskDelay waits relative to now.
vTaskDelayUntil waits relative to the previous scheduled wake time.

Use vTaskDelay for pauses.
Use vTaskDelayUntil for periodic tasks.

Tick rate controls time granularity.
Priority and interrupt behavior control when a Ready task actually runs.
```

## Related Lab

- [Lab 01: Periodic tasks](../../labs/01-periodic-tasks/README.md)
