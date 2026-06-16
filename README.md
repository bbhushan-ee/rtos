# RTOS Learning Journey

This repository is a structured learning workspace for moving from bare-metal
STM32 development through RTOS-based embedded software and into Linux kernel
and device driver development.

It assumes you already know:

- Embedded C
- STM32 bare-metal development
- Interrupts and NVIC basics
- Timers, GPIO, UART/SPI/I2C style peripherals
- Basic linker/startup concepts

The focus is therefore not "how microcontrollers work", but how to design,
debug, and reason about systems built on FreeRTOS and Zephyr.

## Learning Tracks

1. [RTOS core concepts](docs/roadmap.md)
2. [FreeRTOS track](freertos/README.md)
3. [Zephyr track](zephyr/README.md)
4. [Hands-on labs](labs/README.md)
5. [FreeRTOS vs Zephyr comparisons](comparisons/freertos-vs-zephyr.md)
6. [Linux kernel and driver track](linux/README.md)

## Refresh Notes

- [Phase 0 foundations](docs/phase-0-foundations/README.md)

## Lesson Notes

- [Phase 1 RTOS mental model](docs/phase-1-rtos-mental-model/README.md)
- [STM32F746G-DISCO product learning plan](docs/stm32f746g-disco-product-plan.md)

## Learning Workflow

- Follow [the roadmap](docs/roadmap.md) in order.
- When saying "move on", create or update the document for the next roadmap
  topic before continuing.
- Intermediate questions should also be folded back into the relevant note when
  they clarify the topic.

## Suggested Order

1. Study the RTOS scheduler and synchronization model.
2. Build small FreeRTOS examples on STM32 or QEMU.
3. Learn FreeRTOS debugging and failure modes.
4. Move to Zephyr's build, configuration, device tree, and driver model.
5. Rebuild selected FreeRTOS labs in Zephyr.
6. Compare tradeoffs between a small RTOS kernel and a full embedded OS stack.
7. Follow the [Linux transition roadmap](docs/linux-transition-roadmap.md).

## Repository Layout

```text
rtos-learning/
├── docs/          General roadmap, notes, glossary, references
├── freertos/      FreeRTOS learning track and examples
├── zephyr/        Zephyr learning track and examples
├── firmware/      Buildable board-backed firmware apps
├── labs/          Hands-on exercises
├── linux/         Linux systems, kernel module, and driver track
├── comparisons/   Concept and architecture comparisons
├── boards/        Board-specific notes
├── tools/         Setup scripts and helper tools
├── external/      Local vendor dependencies, ignored by git
└── resources/     External books, courses, and links
```

## Active Hardware Target

The first board-backed target is
[STM32F746G-DISCO](boards/stm32/README.md) running FreeRTOS.

The long-running product exercise is a
[Telemetry Dashboard and Data Logger](docs/stm32f746g-disco-product-plan.md)
built one RTOS concept at a time.

Bring-up app:

```sh
make f746-print-config
make f746-build
```

Setup details are in
[tools/setup/stm32f746g-disco-freertos.md](tools/setup/stm32f746g-disco-freertos.md).

## Target Outcome

After completing this plan, you should be able to:

- Design task/thread architectures deliberately.
- Choose between queues, semaphores, mutexes, event flags, and notifications.
- Analyze priority inversion, starvation, stack overflows, and timing jitter.
- Port and configure FreeRTOS for STM32-class targets.
- Build Zephyr applications using west, CMake, Kconfig, and devicetree.
- Explain where FreeRTOS and Zephyr differ architecturally.
- Debug RTOS applications using traces, asserts, stack checks, and logs.
- Build, inspect, and debug Linux kernel modules in a controlled environment.
- Explain Linux driver execution contexts, locking choices, and lifetimes.
- Implement a devicetree-described Linux device driver with a userspace test.
