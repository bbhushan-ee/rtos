# Glossary

## RTOS Terms

- **Task/thread**: An independently scheduled execution context with its own stack.
- **Scheduler**: Kernel component that decides which runnable task executes.
- **Preemption**: Replacing the running task when a higher-priority task becomes ready.
- **Blocking**: Suspending a task until time passes or an event occurs.
- **Critical section**: Region where concurrency is restricted, often by disabling interrupts or scheduler switching.
- **Priority inversion**: A high-priority task waits on a lower-priority task holding a shared resource.
- **Priority inheritance**: Temporarily raising a lock holder's priority to reduce priority inversion.
- **Tick**: Periodic kernel time base used for delays and timeouts.
- **Tickless idle**: Suppressing periodic ticks during idle periods to save power.
- **ISR-safe API**: Kernel API variant designed to be called from interrupt context.
- **Stack high-water mark**: Minimum remaining stack observed during runtime.

## FreeRTOS Terms

- **Queue**: Fixed-size message-passing primitive.
- **Direct-to-task notification**: Lightweight per-task notification mechanism.
- **Stream buffer**: Byte-stream communication primitive.
- **Event group**: Bitset used for multi-event synchronization.
- **Software timer**: Timer callback executed by the FreeRTOS timer service task.

## Zephyr Terms

- **West**: Zephyr workspace and project management tool.
- **Kconfig**: Configuration system used to enable features and tune behavior.
- **Devicetree**: Hardware description system used by Zephyr.
- **Overlay**: Devicetree fragment applied on top of a board description.
- **Work queue**: Deferred execution context for work items.
- **Driver model**: Zephyr's structured device initialization and access framework.
