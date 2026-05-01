# RTOS Learning Roadmap

This roadmap is written for an embedded software engineer who already knows
bare-metal STM32 development. It skips MCU fundamentals and focuses on RTOS
concepts, kernel behavior, design tradeoffs, and production debugging.

## Phase 1: RTOS Mental Model

Goal: understand what the kernel is doing and what guarantees it does not give.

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

Exercises:

- Draw a task state diagram from memory.
- For a UART RX path, design three variants: polling, ISR ring buffer, ISR plus RTOS queue.
- Explain what happens when a high-priority task blocks on a queue.
- Estimate task stack requirements for a simple driver pipeline.

## Phase 2: FreeRTOS Fundamentals

Goal: become effective with the small-kernel RTOS model used in many MCU
products.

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

Build milestones:

- Blink multiple LEDs from separate tasks.
- Periodic sensor simulation using `vTaskDelayUntil`.
- UART RX ISR to parser task.
- Producer-consumer queue with backpressure.
- Priority inversion demo and mutex fix.
- Direct-to-task notification replacing a binary semaphore.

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

Output:

- Write a short architecture decision record comparing FreeRTOS and Zephyr for
  one real product idea.
