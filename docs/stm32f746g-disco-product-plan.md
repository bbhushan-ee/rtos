# STM32F746G-DISCO Product Learning Plan

This plan turns the FreeRTOS learning track into one growing board application.
Each exercise should leave the firmware in a working state. The final result is
a small product-like embedded app, not a pile of disconnected demos.

## Product Goal

Build a **Telemetry Dashboard and Data Logger** on the STM32F746G-DISCO.

The first versions use simulated sensor data so the RTOS architecture can be
learned without waiting on every peripheral driver. Later versions replace
simulated sources with real board inputs, LCD/touch UI, UART commands, SD-card
logging, and system health monitoring.

Final app behavior:

- Collect periodic telemetry samples.
- Process samples into current, min, max, average, and status values.
- Show live status on the LCD.
- Accept user input from the button, touch screen, and UART CLI.
- Log selected data to UART and later SD card.
- Monitor task health, stack margins, queue pressure, and missed deadlines.
- Recover or fail loudly using assertions, watchdog policy, and fault records.

## Board Capabilities To Grow Into

- Cortex-M7 with FreeRTOS task scheduling.
- User LED and user button for early feedback.
- LCD and touch controller through the STM32746G-Discovery BSP.
- ST-LINK virtual COM port for UART CLI/log output.
- SDRAM for larger UI buffers and later graphics work.
- SD card and FatFs for data logging.
- Audio/camera/QSPI as optional stretch areas after the RTOS core is solid.

## Architecture

Use an owner-task model: a task owns each complex peripheral or subsystem, and
other tasks communicate with it by queues, stream buffers, message buffers, or
task notifications. Shared writable globals should be rare and debugger-only
state should be explicitly marked as such.

```text
                  +----------------+
 Button/Touch --->| InputTask      |---- input_event_queue ----+
                  +----------------+                           |
                                                               v
 UART RX ISR ---> stream buffer ---> CliTask ---- command_queue ----+
                                                                   |
                                                                   v
                  +----------------+     sample_queue      +----------------+
 periodic tick -->| SensorTask     |---------------------->| ProcessingTask |
                  +----------------+                       +----------------+
                                                                   |
                                            ui_model_queue ---------+
                                            log_message_buffer -----+
                                            storage_queue ----------+
                                                                   |
              +----------------+   +----------------+   +----------------+
              | UiTask         |   | LogTask        |   | StorageTask    |
              | LCD/touch view |   | UART/log text  |   | SD/FatFs logs  |
              +----------------+   +----------------+   +----------------+

              +----------------------------------------------------------+
              | HealthTask: heartbeats, stack marks, queue depth, faults |
              +----------------------------------------------------------+
```

## Main Tasks

`SensorTask`

- Runs periodically with `vTaskDelayUntil`.
- Produces fixed-size `sensor_sample_t` values.
- Starts with simulated wave/counter data.
- Later can read real peripherals.

`ProcessingTask`

- Blocks on the sample queue.
- Computes derived telemetry: latest, min, max, average, alarm state.
- Publishes compact UI model updates and log events.

`UiTask`

- Owns LCD drawing and touch state.
- Never lets other tasks call LCD APIs directly.
- Starts as debugger-visible variables, then becomes LED/button status, then LCD.

`InputTask`

- Debounces button first.
- Later consumes touch events.
- Sends `input_event_t` messages to command or UI logic.

`CliTask`

- Owns command parsing.
- Receives UART bytes through a stream buffer.
- Sends commands such as `start`, `stop`, `rate`, `status`, and `log`.

`LogTask`

- Owns formatted log text.
- Receives variable-length messages through a message buffer.
- Starts with debugger counters, then UART output.

`StorageTask`

- Owns SD/FatFs writes.
- Runs at low priority.
- Uses queue backpressure and a clear drop policy.

`HealthTask`

- Periodically records stack high-water marks.
- Watches task heartbeats.
- Tracks queue usage, missed periods, and assertion/fault state.
- Later kicks the watchdog only when the system is healthy.

## Communication Rules

- Fixed-size telemetry samples: queue.
- Fixed-size UI/input/command events: queue.
- UART RX bytes: stream buffer.
- Variable-length logs: message buffer.
- ISR wakeups: direct-to-task notifications or `FromISR` queue/send APIs.
- Peripheral sharing: prefer one owner task; use mutexes only when ownership
  cannot be cleanly separated.
- Debugger-visible state: `static volatile` globals with names that explain they
  are observation points, not synchronization mechanisms.

## Learning Milestones

| Milestone | RTOS topic | Product feature | Exercise |
| --- | --- | --- | --- |
| 1 | Task creation and priorities | Heartbeat, button, monitor tasks | Review stack sizes, priorities, and blocking points. |
| 2 | Periodic timing | Stable sampling loop | Implement `SensorTask` with `vTaskDelayUntil`. |
| 3 | Queues | Telemetry pipeline | Send `sensor_sample_t` from `SensorTask` to `ProcessingTask`. |
| 4 | Queue sizing/backpressure | Burst handling | Choose queue depth and record send failures or blocked sends. |
| 5 | Message buffers | Logging path | Send formatted status messages to `LogTask`. |
| 6 | Stream buffers | UART CLI input | Move UART RX bytes from ISR to `CliTask`. |
| 7 | Direct notifications | Button/touch wakeup | Replace polling or semaphore handoff with task notification. |
| 8 | Semaphores and mutexes | Shared resource lesson | Build and fix a priority inversion demo. |
| 9 | Software timers | UI timeout/deferred actions | Add a timer for status timeout or periodic UI refresh. |
| 10 | ISR-safe APIs | Correct interrupt handoff | Audit all ISR FreeRTOS calls and priorities. |
| 11 | Stack/heap strategy | Production memory policy | Measure stack margins and choose final heap/static policy. |
| 12 | Runtime stats | System diagnostics | Report task CPU/load and missed deadlines. |
| 13 | LCD UI | Product dashboard | Move latest telemetry and status to LCD. |
| 14 | SD logging | Persistent data log | Add low-priority storage task with drop/backpressure policy. |
| 15 | Watchdog and faults | Product hardening | Kick watchdog only after task health checks pass. |

## Priority Sketch

Initial priorities should stay simple and evolve only when evidence demands it.

```text
Highest practical priority:
  CliTask or InputTask only when unblocking latency matters
  ProcessingTask for bounded telemetry latency
  SensorTask for periodic sampling
  UiTask for human-rate display updates
  LogTask for noncritical text output
  StorageTask for slow SD writes
  HealthTask at low/medium priority depending on watchdog policy
Idle:
  FreeRTOS idle task
```

Do not make a task high priority because it feels important. Make it high
priority only when its deadline is tighter than the work below it.

## Exercise Style

For each milestone:

1. Write the task or primitive yourself.
2. Build with `make f746-build`.
3. Flash with `make f746-flash-openocd`.
4. Observe behavior on LED, debugger variables, UART, LCD, or SD.
5. Ask for review before moving to the next milestone.

Review should check:

- Blocking behavior: no accidental busy loops.
- Priority choices: no unjustified high-priority work.
- Ownership: one task owns each complex peripheral.
- Communication primitive: queue, stream buffer, message buffer, notification,
  semaphore, or mutex chosen deliberately.
- Failure policy: `configASSERT`, send failures, malloc failures, and stack
  overflows are visible.

## Current Learning Detour

We are temporarily using:

```text
firmware/apps/freertos_bringup
```

as a synchronization sandbox before applying the ideas back to the product app.

Completed in the sandbox:

- Event queue for fixed-size `app_event_t` messages.
- UART stream buffer and single UART owner task.
- Stats mutex and log mutex exercises.
- Button EXTI -> direct task notification -> button event task.
- Counting semaphore + reusable log/data buffer pool.
- One-shot software timer for button debounce.
- ISR-safe API and interrupt-priority audit.

The synchronization sandbox is restored to a working build. Return to:

```text
firmware/apps/telemetry_dashboard
```

and apply the cleaned-up product architecture. The next product milestone is a
clean PI11 button `InputTask` using a direct notification and one-shot debounce
timer.

Keep the existing `LogTask` owner model for the real app. The mutex experiment
is only to learn the primitive and its tradeoffs.
