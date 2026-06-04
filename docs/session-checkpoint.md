# Learning Session Checkpoint

Use this file at the start of a new session to quickly recover the current
learning context.

Last updated: 2026-06-04

## Current Position

Phase: Linux userspace foundations, with RTOS product verification still open

Current topic:

- Linux Lab 03 active: pthreads and races
- Open RTOS product task: verify Telemetry Dashboard touchscreen input

Current note:

- [Linux Lab 03 notes](../linux/labs/03-pthreads-and-races/notes.md)
- [Linux Lab 02 notes](../linux/labs/02-blocking-io-poll/notes.md)
- [Linux Lab 01 notes](../linux/labs/01-elf-and-syscalls/notes.md)
- [FreeRTOS notes](../freertos/notes.md)

Current roadmap entry:

- [Linux transition roadmap](linux-transition-roadmap.md#stage-1-linux-userspace-foundations)
- [Linux progress ledger](../linux/progress.md)
- [Roadmap Phase 2 topics](roadmap.md#phase-2-freertos-fundamentals)

Strategic next track:

- [Linux kernel and device driver transition](linux-transition-roadmap.md)
- [Linux progress ledger](../linux/progress.md)

The RTOS work is now a bounded bridge into Linux. Finish the active hardware
verification and the transferable concurrency lessons, use a narrow Zephyr
port for devicetree and driver-model exposure, then move aggressively into the
Linux track. Linux Lab 01 can be started immediately because it is independent
of the hardware checkpoint.

Linux Lab 01 is complete. The lab covered ELF `DYN`/PIE vs `EXEC`/non-PIE,
`_start` vs `main`, `nm`, `objdump`, `readelf` headers/sections/segments,
dynamic dependencies with `ldd`, PLT (Procedure Linkage Table), GOT (Global
Offset Table), libc wrappers, file descriptors, stdout buffering, `strace`
startup phases, `brk`, `mmap`, `mprotect`, runtime setup before `main()`,
paths, permissions, `errno`, partial writes, and `EINTR`. The learner
implemented a robust `write_all()` loop and compared PIE and non-PIE builds.
Detailed notes are in
[Linux Lab 01 notes](../linux/labs/01-elf-and-syscalls/notes.md).

Linux Lab 02 is active. The first program is
[poll_stdin.c](../linux/labs/02-blocking-io-poll/poll_stdin.c). It monitors
stdin fd 0 with `poll()`, waits up to 3000 ms, reads available bytes with
`read()`, exits on EOF or `quit`, and handles `EINTR`, `POLLERR`, `POLLNVAL`,
and `POLLHUP`. A pipe smoke test has passed:

```text
printf 'hello\nquit\n' | ./build/poll_stdin
```

The matching `strace` showed:

```text
poll([{fd=0, events=POLLIN}], 1, 3000) = 1
read(0, "hello\nquit\n", 128) = 11
```

Linux Lab 03 is active. The first program is
[bounded_queue.c](../linux/labs/03-pthreads-and-races/bounded_queue.c). It
implements a bounded producer-consumer queue using one mutex, `not_empty` and
`not_full` condition variables, one producer thread, and one consumer thread.
The normal build runs cleanly and reports:

```text
consumer done, final sum=136
```

The ThreadSanitizer binary builds, but currently fails to run in this
environment with an unexpected memory mapping error. Treat that as a tooling
limitation unless reproduced elsewhere.

End-of-day Lab 03 checkpoint: bounded_queue.c is now heavily commented for
teaching. It explains shared queue state, ring-buffer ownership, mutex
protection, condition-variable waits, `signal` vs `broadcast`, `done` shutdown,
thread function arguments, `pthread_join()`, and cleanup lifetime. A separate
[race_counter.c](../linux/labs/03-pthreads-and-races/race_counter.c) was added
as an intentionally racy ThreadSanitizer use case. It builds normally and with
`-fsanitize=thread`; the normal run may look correct, while the TSan runtime is
currently blocked by the environment's unexpected memory mapping error.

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
Verify TouchTask -> input-event queue -> command queue reporting toggle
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
records debugger-visible g_button_event_count and g_last_input_event. It
publishes a toggle command so ProcessingTask can pause or resume periodic
temperature reporting without stopping sensor sampling.

Product logging path now added:
ProcessingTask and CliTask format complete log records, send them through a
message buffer under a short send-side mutex, and LogTask remains the only UART
writer. g_log_message_drop_count records backpressure drops. HealthTask updates
stack measurements silently for the on-demand stacks command.

Product CLI receive path now added:
USART1 RX interrupt bytes flow through a BSP callback into a stream buffer.
CliTask assembles newline-terminated commands and sends replies through the
existing LogTask-owned message buffer. The commands are help, status, stacks,
start, stop, and rate. HealthTask refreshes stack high-water marks periodically,
while the stacks command prints the latest snapshot only when requested.

Product command path now added:
InputEventTask publishes toggle commands and CliTask publishes start or stop
commands through the fixed-size app command queue. ProcessingTask is the single
owner that applies telemetry-reporting state changes. The `rate <ms>` CLI
command demonstrates a typed command carrying a numeric payload.

Product UI model path now added:
ProcessingTask publishes compact telemetry snapshots through a one-item
overwrite queue. UiTask receives the latest model and records debugger-visible
g_ui_model values at a human-facing 500 ms cadence. Intermediate 100 ms sensor
models are deliberately coalesced so the LCD path does not render stale frames.
UiTask now owns the STM32F746G-DISCO LCD through an app-local adapter. The LCD
shows temperature statistics, sample count, UART reporting period, and
reporting state. The product app now uses the board's 200 MHz PLL clock so LTDC
and framebuffer SDRAM run with the expected timings.

Product touch path now added:
TouchTask polls the FT5336 controller over I2C3 every 50 ms. Each new press
publishes an INPUT_EVENT_TOUCH_PRESS item with x/y coordinates through the
existing input-event queue. InputEventTask hit-tests the tap against the LCD
START and STOP controls and sends the matching command. Taps outside both
controls are ignored. The PI11 button retains its reporting-toggle behavior.
```

Return-to-product rule:

```text
Return to telemetry_dashboard after finishing the synchronization fundamentals:
queue/stream buffer, mutex/log mutex, binary semaphore from EXTI, counting
semaphore buffer pool, priority inversion/priority inheritance, direct task
notifications, and software timers.
```

## Next Move

1. Choose the next track step:
   - Continue Linux Lab 03: explain shared state, mutex protection,
     `pthread_cond_wait()`, `not_empty`, `not_full`, why waits use `while`,
     and the deliberate `race_counter.c` data race.
   - Or return to Telemetry Dashboard touch-path hardware verification.
2. If continuing Linux, answer the Lab 03 questions in
   [Linux Lab 03 notes](../linux/labs/03-pthreads-and-races/notes.md), then add
   a deliberate race experiment if useful.
3. If returning to hardware, flash the telemetry dashboard build, open USART1
   at 115200 baud, confirm the LCD shows `START` and `STOP`, and verify touch
   events update `g_touch_ready`, `g_touch_press_count`, `g_last_touch_event`,
   and `g_touch_read_error_count`.

## Session Rules

- Start each session by reading this file first.
- Then read the active roadmap section and matching note.
- Update this file whenever the current topic changes.
- Keep the product context and return-to-product rule visible here.
- Keep this file short: it should say where we are, what matters, and what to do
  next.
