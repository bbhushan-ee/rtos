# FreeRTOS vs Zephyr

## High-Level Difference

FreeRTOS is primarily a small RTOS kernel. Zephyr is a broader embedded
platform that includes an RTOS kernel, build system, hardware description,
driver model, configuration system, networking, filesystems, shells, and many
optional subsystems.

## When FreeRTOS Fits Well

- Product has a small number of peripherals.
- Existing STM32 HAL or low-level drivers are already used.
- You want direct control over startup, memory, and drivers.
- Build system simplicity matters.
- Team wants a small kernel with limited framework behavior.
- Certification or vendor ecosystem requires FreeRTOS.

## When Zephyr Fits Well

- Product needs board portability.
- Product needs reusable driver and subsystem support.
- Application may need Bluetooth, networking, USB, shell, settings, or logging.
- Hardware description through devicetree is useful.
- Configuration through Kconfig is acceptable.
- Team can absorb a larger framework and build system.

## Concept Mapping

| Concept | FreeRTOS | Zephyr |
| --- | --- | --- |
| Task/thread | Task | Thread |
| Queue | Queue, stream buffer, message buffer | Message queue, FIFO, pipe |
| Semaphore | Binary/counting semaphore | Semaphore |
| Mutex | Mutex with priority inheritance | Mutex |
| Event flags | Event groups | Events, poll, signals, semaphores |
| Deferred work | Task notification, timer task, custom worker task | Work queue, delayed work |
| Config | `FreeRTOSConfig.h` | Kconfig, `prj.conf` |
| Hardware description | Usually board code/HAL config | Devicetree |
| Build system | Project-defined | West plus CMake |

## Engineering Tradeoffs

FreeRTOS makes kernel behavior easier to see because there is less framework
around the application. That is useful for learning scheduling, synchronization,
and interrupt handoff.

Zephyr introduces more concepts up front, but gives stronger structure for
portable applications and larger products. The main learning challenge is that
kernel APIs, build configuration, devicetree, and drivers are connected.

## Decision Checklist

Use this checklist when comparing both for a real product:

- Which peripherals and protocols are required?
- Is board portability important?
- How much existing bare-metal or HAL code must be reused?
- How constrained are flash and RAM?
- What debugging tools are available?
- Who will maintain build and configuration infrastructure?
- Is the driver model helpful or restrictive?
- Are networking, Bluetooth, USB, shell, or settings needed?
