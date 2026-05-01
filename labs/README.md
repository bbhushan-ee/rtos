# Labs

Each lab should be small enough to complete in one focused session. Prefer
working code plus notes over large unfinished experiments.

## Lab Format

Each lab directory should contain:

```text
README.md       Goal, target board, expected behavior
freertos/       FreeRTOS implementation, if applicable
zephyr/         Zephyr implementation, if applicable
notes.md        Measurements, issues, and conclusions
```

## Lab Roadmap

### 01: Periodic Tasks

Build periodic tasks and measure jitter.

Concepts:

- Task scheduling
- `delay until` style APIs
- Tick rate impact
- Deadline misses

### 02: ISR to Task Handoff

Move work out of interrupt context into task/thread context.

Concepts:

- ISR-safe APIs
- Latency
- Data ownership
- Interrupt priority constraints

### 03: Producer-Consumer Queue

Model sensor acquisition and processing with overload conditions.

Concepts:

- Queue depth
- Backpressure
- Timeouts
- Data loss policy

### 04: Priority Inversion

Create and fix priority inversion.

Concepts:

- Mutexes
- Priority inheritance
- CPU-bound medium-priority interference
- Lock duration

### 05: Software Timers and Deferred Work

Compare timer callbacks, task notifications, and work queues.

Concepts:

- Timer execution context
- Callback restrictions
- Deferred processing
- Periodic vs one-shot timers

### 06: Stack and Heap Failure Modes

Intentionally cause stack and allocation failures in a controlled way.

Concepts:

- Stack high-water marks
- Overflow hooks
- Heap selection
- Defensive asserts

### 07: Watchdog and Health Monitor

Implement task liveness checks.

Concepts:

- Heartbeats
- Watchdog feeding policy
- Fault containment
- Recovery strategy

### 08: Low Power Idle

Explore idle hooks or tickless behavior.

Concepts:

- Idle task
- Tickless idle
- Wakeup sources
- Power vs latency tradeoffs
