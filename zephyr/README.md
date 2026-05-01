# Zephyr Track

Zephyr is not just a small RTOS kernel. Treat it as an embedded software
platform with its own build system, configuration system, hardware description
model, driver model, and subsystem architecture.

## Study Sequence

1. West workspace and module layout
2. Application directory structure
3. CMake basics for Zephyr apps
4. Kconfig
5. Devicetree and overlays
6. Threads, semaphores, mutexes, FIFOs, and message queues
7. Work queues and delayed work
8. Logging
9. Device model
10. GPIO, UART, timers, and sensor APIs
11. Shell subsystem
12. Testing with `ztest`

## Projects

### 1. Hello Board

Build and flash a minimal app on your chosen board.

Learning goals:

- West commands
- Board selection
- Build directory management

### 2. GPIO and Devicetree

Blink an LED using a devicetree alias rather than hardcoded pins.

Learning goals:

- Devicetree aliases
- GPIO device access
- Board portability

### 3. Thread Synchronization

Create producer and consumer threads using semaphores and message queues.

Learning goals:

- Zephyr thread creation
- Synchronization APIs
- Timeout behavior

### 4. Work Queue UART Parser

Receive UART data and defer parsing to a work queue.

Learning goals:

- ISR-to-thread handoff
- Work queues
- Driver API usage

### 5. Runtime Diagnostics Shell

Add shell commands that print system state.

Learning goals:

- Shell subsystem
- Logging
- Runtime observability

### 6. FreeRTOS Lab Port

Port one FreeRTOS exercise to Zephyr and compare code shape, configuration,
debugging, and portability.

Learning goals:

- Architecture comparison
- Zephyr idioms
- API mapping

## Debugging Checklist

- Enable logging deliberately.
- Keep board overlays small and readable.
- Track Kconfig changes in `prj.conf`.
- Avoid hardcoded hardware assumptions when devicetree can express them.
- Separate application logic from Zephyr-specific device access where practical.
