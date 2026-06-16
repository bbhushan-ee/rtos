# RTOS Learning Roadmap

This roadmap is written for an embedded software engineer who already knows
bare-metal STM32 development. It skips MCU fundamentals and focuses on RTOS
concepts, kernel behavior, design tradeoffs, and production debugging.

Follow the roadmap in order. For each topic, read or write the matching note,
complete the hands-on exercise, and only then move to the next topic. When
moving on, create or update the document for the next roadmap topic first.
Intermediate questions should also be folded back into the relevant note when
they clarify the topic. At the start of each learning session, read the
[session checkpoint](session-checkpoint.md) first. When the current topic
changes, update that checkpoint so the next session can resume quickly.

## Document Links

Core docs:

- [Phase 0 foundations](phase-0-foundations/README.md)
- [Learning session checkpoint](session-checkpoint.md)
- [STM32F746G-DISCO product learning plan](stm32f746g-disco-product-plan.md)
- [Bare-metal refresh: NVIC, linker, and startup](phase-0-foundations/bare-metal-refresh.md)
- [Phase 1 RTOS mental model](phase-1-rtos-mental-model/README.md)
- [RTOS mental model: tasks, scheduler, priority, and blocking](phase-1-rtos-mental-model/rtos-mental-model.md)
- [Time and periodic tasks](phase-1-rtos-mental-model/time-and-periodic-tasks.md)
- [Glossary](glossary.md)
- [References](references.md)

Learning tracks:

- [FreeRTOS track](../freertos/README.md)
- [FreeRTOS notes](../freertos/notes.md)
- [Zephyr track](../zephyr/README.md)
- [Zephyr notes](../zephyr/notes.md)
- [Linux kernel and driver track](../linux/README.md)
- [Linux transition roadmap](linux-transition-roadmap.md)
- [Linux transition progress](../linux/progress.md)

Labs:

- [Labs overview](../labs/README.md)
- [Lab 01: Periodic tasks](../labs/01-periodic-tasks/README.md)
- [Lab 02: ISR to task handoff](../labs/02-isr-to-task-handoff/README.md)
- [Lab 03: Producer-consumer queue](../labs/03-producer-consumer-queue/README.md)
- [Lab 04: Priority inversion](../labs/04-priority-inversion/README.md)
- [Lab 05: Software timers and deferred work](../labs/05-software-timers-and-deferred-work/README.md)
- [Lab 06: Stack and heap failure modes](../labs/06-stack-and-heap-failure-modes/README.md)
- [Lab 07: Watchdog and health monitor](../labs/07-watchdog-and-health-monitor/README.md)
- [Lab 08: Low-power idle](../labs/08-low-power-idle/README.md)

Comparisons:

- [FreeRTOS vs Zephyr](../comparisons/freertos-vs-zephyr.md)
- [Scheduler comparison](../comparisons/scheduler.md)
- [Memory model comparison](../comparisons/memory-model.md)
- [Driver model comparison](../comparisons/driver-model.md)

Setup and resources:

- [Boards](../boards/README.md)
- [STM32 boards](../boards/stm32/README.md)
- [STM32F746G-DISCO FreeRTOS setup](../tools/setup/stm32f746g-disco-freertos.md)
- [QEMU boards](../boards/qemu/README.md)
- [Tools](../tools/README.md)
- [Setup tools](../tools/setup/README.md)
- [Scripts](../tools/scripts/README.md)
- [Resources](../resources/README.md)
- [Books](../resources/books.md)
- [Courses](../resources/courses.md)
- [Links](../resources/links.md)

## Phase 1: RTOS Mental Model

Goal: understand what the kernel is doing and what guarantees it does not give.

Notes:

- [RTOS mental model: tasks, scheduler, priority, and blocking](phase-1-rtos-mental-model/rtos-mental-model.md)
- [Time and periodic tasks](phase-1-rtos-mental-model/time-and-periodic-tasks.md)

Topics:

- Tasks, threads, context switches, and scheduler states
- Preemptive vs cooperative scheduling
- Tick-based vs tickless operation
- Blocking, polling, yielding, and sleeping
- Priority assignment as a design tool
- Critical sections and interrupt masking
- ISR-to-task handoff patterns
- Stack ownership per task/thread
- Shared state, race conditions, and memory visibility

Topic exercises:

- Tasks, threads, context switches, and scheduler states: draw the task state
  diagram and annotate where a context switch can happen.
- Preemptive vs cooperative scheduling: write two pseudocode task loops, one
  that depends on preemption and one that cooperatively calls `taskYIELD()`.
- Tick-based vs tickless operation: calculate tick duration for 100 Hz, 250 Hz,
  and 1000 Hz, then list what timing precision each can realistically provide.
- Blocking, polling, yielding, and sleeping: rewrite one busy-wait loop into an
  event-based wait using a semaphore, queue, or task notification.
- Priority assignment as a design tool: assign priorities to LED, UART parser,
  sensor sampling, logging, and watchdog tasks, then justify each priority.
- Critical sections and interrupt masking: mark the smallest critical section
  needed to protect a shared counter updated by a task and an ISR.
- ISR-to-task handoff patterns: sketch three UART RX designs: ISR ring buffer,
  ISR to queue, and ISR to task notification.
- Stack ownership per task/thread: estimate stack needs for LED, UART parser,
  logging, and sensor tasks, then identify which one is most likely to overflow.
- Shared state, race conditions, and memory visibility: identify the shared
  variables in a producer-consumer example and decide whether each needs a
  queue, mutex, critical section, or `volatile`.

## Phase 2: FreeRTOS Fundamentals

Goal: become effective with the small-kernel RTOS model used in many MCU
products.

Notes:

- [FreeRTOS notes](../freertos/notes.md)
- [Time and periodic tasks](phase-1-rtos-mental-model/time-and-periodic-tasks.md)

Topics:

- `FreeRTOSConfig.h`
- Task creation and task priorities
- `vTaskDelay` vs `vTaskDelayUntil`
- Queues, stream buffers, and message buffers
- Binary semaphores, counting semaphores, mutexes
- Priority inheritance
- Direct-to-task notifications
- Software timers
- ISR-safe APIs
- Heap implementations
- Stack overflow checking and malloc failure hooks

Topic exercises:

- `FreeRTOSConfig.h`: create a commented checklist of the key config macros you
  must verify before starting a FreeRTOS project.
- Task creation and task priorities: design three tasks with names, stack
  sizes, priorities, and expected blocking points.
- `vTaskDelay` vs `vTaskDelayUntil`: write two periodic blink loops and explain
  which one drifts.
- Queues, stream buffers, and message buffers: choose the right primitive for
  sensor samples, UART bytes, and variable-length log messages.
- Binary semaphores, counting semaphores, mutexes: map each primitive to one
  real use case and one misuse case.
- Priority inheritance: draw the three-task priority inversion timeline and
  show how a mutex changes it.
- Direct-to-task notifications: replace a binary semaphore handoff with a task
  notification in pseudocode.
- Software timers: decide which work belongs inside a timer callback and which
  work should be deferred to a task.
- ISR-safe APIs: list the FreeRTOS `FromISR` APIs you would use for queue,
  semaphore, and notification handoff.
- Heap implementations: compare `heap_1` through `heap_5` and choose one for a
  small fixed-task product.
- Stack overflow checking and malloc failure hooks: write the failure handling
  policy for stack overflow and allocation failure.

Build milestones:

- Blink multiple LEDs from separate tasks.
- Periodic sensor simulation using `vTaskDelayUntil`.
- UART RX ISR to parser task.
- Producer-consumer queue with backpressure.
- Priority inversion demo and mutex fix.
- Direct-to-task notification replacing a binary semaphore.

These milestones feed the board-backed
[Telemetry Dashboard and Data Logger](stm32f746g-disco-product-plan.md).

## Phase 3: FreeRTOS Debugging and Design

Goal: move from API familiarity to system-level RTOS engineering.

Topics:

- Runtime stats
- Trace hooks
- Stack high-water marks
- Deadlock and starvation detection
- Queue sizing
- Worst-case blocking time
- Interrupt priority rules on Cortex-M
- FreeRTOS assert strategy
- Low-power and tickless idle

Topic exercises:

- Runtime stats: define what CPU usage information you want per task and how
  often it should be sampled.
- Trace hooks: list three scheduler events worth tracing during a missed
  deadline bug.
- Stack high-water marks: create a table for expected stack use, measured
  high-water mark, and final stack margin.
- Deadlock and starvation detection: write symptoms and likely causes for one
  deadlock case and one starvation case.
- Queue sizing: calculate queue depth for a producer that can burst faster than
  the consumer for 200 ms.
- Worst-case blocking time: identify every place a high-priority task can wait
  and estimate its maximum wait.
- Interrupt priority rules on Cortex-M: mark which ISRs may call FreeRTOS APIs
  and which must never call them.
- FreeRTOS assert strategy: list what information should be captured when
  `configASSERT` fires.
- Low-power and tickless idle: identify which tasks and timers prevent long
  idle windows.

Build milestones:

- Add stack usage reporting to every task.
- Create a load generator and observe missed deadlines.
- Capture task runtime stats.
- Intentionally break interrupt priority rules and document the failure mode.
- Implement a watchdog strategy for task liveness.

## Phase 4: Zephyr Fundamentals

Goal: learn Zephyr as an embedded platform, not just an RTOS kernel.

Topics:

- West workspace model
- CMake application structure
- Kconfig
- Devicetree
- Boards, shields, and overlays
- Threads and work queues
- Kernel synchronization primitives
- Logging subsystem
- Device driver model
- GPIO, UART, timers, and sensor APIs
- Shell subsystem

Topic exercises:

- West workspace model: draw the workspace layout and label where Zephyr,
  modules, and the application live.
- CMake application structure: identify the minimum files needed for a Zephyr
  application and what each one does.
- Kconfig: add a mock feature flag and describe how it changes compiled code.
- Devicetree: trace an LED alias from devicetree to application code.
- Boards, shields, and overlays: write when to use a board definition versus an
  application overlay.
- Threads and work queues: convert one FreeRTOS task-plus-notification design
  into a Zephyr thread or work queue design.
- Kernel synchronization primitives: choose Zephyr primitives for queue,
  semaphore, mutex, and event signaling use cases.
- Logging subsystem: define log modules and levels for driver, app, and
  communication code.
- Device driver model: trace how an application gets a device pointer and calls
  a driver API.
- GPIO, UART, timers, and sensor APIs: sketch a portable LED blink and UART RX
  design using Zephyr APIs.
- Shell subsystem: design three diagnostic shell commands for task state,
  queue depth, and system health.

Build milestones:

- Build and run `hello_world`.
- Blink LED using Zephyr GPIO APIs.
- Add a custom thread and semaphore.
- Move deferred work into a work queue.
- Add logging with module log levels.
- Use devicetree aliases for board portability.

## Phase 5: Zephyr System Design

Goal: understand how Zephyr supports larger embedded products.

Topics:

- Application configuration layering
- Custom board definitions
- Custom devicetree bindings
- Driver initialization levels
- Power management
- Settings subsystem
- Shell commands for diagnostics
- Bluetooth, networking, or USB depending on product interest
- Testing with `ztest`

Topic exercises:

- Application configuration layering: list which settings belong in default
  config, board config, and local debug config.
- Custom board definitions: draft the files needed for a custom STM32 board.
- Custom devicetree bindings: write the properties a simple custom sensor
  binding would need.
- Driver initialization levels: place three drivers into appropriate init
  levels and justify the ordering.
- Power management: identify which peripherals can sleep and what wakes them.
- Settings subsystem: choose three values that should persist across reboot.
- Shell commands for diagnostics: define command names, arguments, and outputs
  for a field-debug shell.
- Bluetooth, networking, or USB depending on product interest: choose one stack
  and list the minimum sample app to build first.
- Testing with `ztest`: write one hardware-independent test case for parsing or
  state-machine logic.

Build milestones:

- Port one FreeRTOS lab to Zephyr.
- Create a board overlay for your STM32 target.
- Add a shell command to inspect system state.
- Build a small driver-like module around an existing peripheral.
- Add a `ztest` test for non-hardware logic.

## Phase 6: Architecture Comparison

Goal: know when to choose FreeRTOS, Zephyr, or bare metal.

Compare:

- Kernel size and complexity
- Build system complexity
- Driver model
- Configuration model
- Board portability
- Certification and product constraints
- Debugging workflow
- Long-term maintainability

Topic exercises:

- Kernel size and complexity: compare what code is pulled into a minimal
  FreeRTOS app versus a minimal Zephyr app.
- Build system complexity: list the files and commands needed to build each
  system from clean checkout.
- Driver model: compare direct register/HAL access with Zephyr's device model
  for one peripheral.
- Configuration model: map one product feature through FreeRTOS config and
  Zephyr Kconfig/devicetree.
- Board portability: describe what changes when moving from one STM32 board to
  another in both ecosystems.
- Certification and product constraints: list constraints that would favor a
  small kernel versus a larger platform.
- Debugging workflow: define the first five things to inspect when a task stops
  running in each system.
- Long-term maintainability: write the risks of maintaining custom drivers,
  board ports, and configuration over several product releases.

Output:

- Write a short architecture decision record comparing FreeRTOS and Zephyr for
  one real product idea.

## Next Track: Linux Kernel and Device Drivers

After the bounded RTOS bridge, continue with the
[Linux transition roadmap](linux-transition-roadmap.md). The existing
FreeRTOS and Zephyr exercises are preparation for Linux concurrency, driver
architecture, devicetree, and debugging; they are not prerequisites to exhaust
before starting Linux userspace work.
