# Learning Session Checkpoint

Use this file at the start of a new session to quickly recover the current
learning context.

Last updated: 2026-05-31

## Current Position

Phase: Telemetry Dashboard product integration

Current topic:

- Telemetry Dashboard: verify message-buffer logging path

Current note:

- [FreeRTOS notes](../freertos/notes.md)

Current roadmap entry:

- [Roadmap Phase 2 topics](roadmap.md#phase-2-freertos-fundamentals)
- [STM32F746G-DISCO product learning plan](stm32f746g-disco-product-plan.md)

## Where We Left Off

We have completed these Phase 1 topics:

```text
Tasks, threads, context switches, and scheduler states
Preemptive vs cooperative scheduling
Tick-based vs tickless operation
Blocking, polling, yielding, and sleeping
Priority assignment as a design tool
Critical sections and interrupt masking
ISR-to-task handoff patterns
Stack ownership per task/thread
Shared state, race conditions, and memory visibility
```

The completed hardware exercises:

```text
Temperature SensorTask -> queue -> ProcessingTask -> queue -> UART LogTask
Queue backpressure counters: produced, processed, dropped, max depth
```

The active topic is now:

```text
Verify formatted UART logs flow through the LogTask-owned message buffer
```

The matching note now explains:

- Binary semaphores signal one-bit events.
- Counting semaphores count identical available resources or repeated events.
- Mutexes protect exclusive access to a shared resource and provide priority
  inheritance.
- Owner-task designs are often cleaner than letting many tasks take a peripheral
  mutex.
- Queues carry fixed-size structured messages.
- Stream buffers carry raw bytes and can partially send data.
- Log mutexes protect complete log records when multiple tasks write to the
  same stream buffer.
- ISRs that call FreeRTOS `FromISR` APIs must obey the interrupt priority
  ceiling.
- Direct-to-task notifications can replace a binary semaphore for one specific
  task wakeup; we already used this pattern for stack-health logging.
- Software timers run callbacks in the FreeRTOS timer service task, not inside
  hardware interrupt context.
- ISR code must use matching `...FromISR()` APIs and request a context switch
  with `portYIELD_FROM_ISR()` when it unblocks a higher-priority task.
- `heap_4.c` is the current FreeRTOS heap implementation; it supports freeing
  allocations and merges adjacent free blocks.
- `configCHECK_FOR_STACK_OVERFLOW=2`, the malloc-failure hook, and the
  debugger-stop assertion path are enabled in `freertos_bringup`.

Current hardware/lab progress:

```text
freertos_bringup now has an event queue, UART stream buffer, stats mutex,
log mutex exercise, BSP support for PI11 button EXTI, and a counting semaphore
log-buffer pool exercise. The PI11 EXTI path now uses a direct task
notification, and ButtonTask starts a one-shot debounce timer.

The working sandbox image builds cleanly again after the exercises.
```

Why we are in `freertos_bringup`:

```text
freertos_bringup is the RTOS primitive sandbox. We deliberately keep these
experiments out of telemetry_dashboard so the product app stays clean.
```

Telemetry product context:

```text
Product app: firmware/apps/telemetry_dashboard
Goal: Telemetry Dashboard and Data Logger on STM32F746G-DISCO.
Current product baseline: temperature sensor -> processing -> UART logging,
with stack-health logging and BSP UART/temperature support.

Product input path now added:
PI11 EXTI -> direct task notification -> InputTask -> one-shot debounce timer.
Accepted presses are published as input_event_t queue items. InputEventTask
records debugger-visible g_button_event_count and g_last_input_event. It also
publishes telemetry_control_t through a one-item overwrite queue so
ProcessingTask can pause or resume periodic temperature reporting without
stopping sensor sampling.

Product logging path now added:
ProcessingTask and HealthTask format complete log records, send them through a
message buffer under a short send-side mutex, and LogTask remains the only UART
writer. g_log_message_drop_count records backpressure drops.
```

Return-to-product rule:

```text
Return to telemetry_dashboard after finishing the synchronization fundamentals:
queue/stream buffer, mutex/log mutex, binary semaphore from EXTI, counting
semaphore buffer pool, priority inversion/priority inheritance, direct task
notifications, and software timers.
```

## Next Move

1. Flash the telemetry dashboard build.
2. Confirm temperature and stack-health UART records still print as complete
   lines.
3. Press PI11 once and confirm temperature lines pause while stack-health lines
   continue through the message buffer.
4. Press PI11 again and confirm temperature lines resume.
5. Watch `g_log_message_drop_count`; it should stay at zero during normal use.

## Session Rules

- Start each session by reading this file first.
- Then read the active roadmap section and matching note.
- Update this file whenever the current topic changes.
- Keep the product context and return-to-product rule visible here.
- Keep this file short: it should say where we are, what matters, and what to do
  next.
