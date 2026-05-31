# FreeRTOS Track

FreeRTOS is the best first RTOS target for this repository because it keeps the
kernel model visible. You will spend most of your time reasoning about tasks,
priorities, synchronization, interrupts, and memory.

## Assumed Target

Start with one of:

- STM32F746G-DISCO Discovery board
- QEMU Cortex-M target
- Existing STM32 board you already use

This repo now has a first STM32F746G-DISCO bring-up app under
[firmware/apps/freertos_bringup](../firmware/apps/freertos_bringup/README.md).
Use it as the baseline for the FreeRTOS exercises and grow the BSP in
[firmware/platform/stm32f746g_disco](../firmware/platform/stm32f746g_disco/README.md).

## Study Sequence

1. Kernel configuration
2. Task lifecycle and scheduling
3. Time delays and periodic tasks
4. Queues and producer-consumer design
5. Semaphores, mutexes, and priority inheritance
6. Direct-to-task notifications
7. Event groups
8. Software timers
9. ISR integration
10. Memory allocation and stack sizing
11. Runtime stats and tracing
12. Low-power and tickless idle

## Projects

### 1. Multi-Task Blink

Create three tasks with different periods. Use `vTaskDelayUntil` and verify
stable periodic behavior.

Learning goals:

- Task creation
- Priority assignment
- Periodic scheduling
- Measuring jitter

### 2. UART RX Pipeline

Use a UART RX interrupt to wake a parser task.

Implement variants:

- ISR gives binary semaphore
- ISR sends to queue
- ISR writes stream buffer
- ISR sends direct-to-task notification

Learning goals:

- ISR-safe APIs
- Data ownership
- Latency vs overhead

### 3. Producer-Consumer Queue

Create a simulated sensor producer and a processing consumer. Add overload
conditions and observe queue fill behavior.

Learning goals:

- Queue sizing
- Backpressure
- Timeout handling
- Data loss policy

### 4. Priority Inversion Demo

Use three tasks:

- High-priority task waits for a mutex
- Medium-priority task consumes CPU
- Low-priority task holds the mutex

Show the problem, then fix it with a FreeRTOS mutex.

Learning goals:

- Priority inversion
- Priority inheritance
- Lock duration

### 5. Watchdog and Liveness

Create a monitor task that checks whether critical tasks are alive.

Learning goals:

- Heartbeats
- Failure detection
- Watchdog design
- Avoiding false positives

## Debugging Checklist

- Enable `configASSERT`.
- Enable stack overflow checking.
- Add malloc failed hook.
- Track stack high-water marks.
- Log task states during fault handling.
- Verify Cortex-M interrupt priorities are valid for FreeRTOS API calls.
