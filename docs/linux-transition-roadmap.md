# Linux Kernel and Device Driver Transition Roadmap

This roadmap moves from STM32 bare-metal and RTOS firmware into embedded Linux
without spending months re-learning concepts you already use professionally.
The emphasis is on architecture, concurrency, observability, and manual build
workflows.

Use [the Linux progress ledger](../linux/progress.md) to track work and
[the Linux lab index](../linux/labs/README.md) for exercises.

## Strategy

Treat the existing FreeRTOS product as a bounded bridge, not a long detour.
Finish the concurrency and debugging lessons that transfer directly to Linux.
Use a narrow Zephyr slice for devicetree, Kconfig, and driver-model exposure.
Then move into Linux userspace and kernel work.

Suggested pace:

| Stage | Focus | Typical duration |
| --- | --- | --- |
| Bridge | FreeRTOS reinforcement and narrow Zephyr transfer | 2-3 weeks |
| Linux foundations | Userspace, syscalls, processes, threads, tooling | 2-3 weeks |
| Kernel internals | Kernel build, modules, execution contexts, debugging | 3-5 weeks |
| Drivers | Character, platform, devicetree, IRQ, MMIO, bus drivers | 5-8 weeks |
| Capstone | End-to-end embedded Linux driver project | 3-5 weeks |

The durations are guidance. Advance when you can explain the failure modes and
debug your work, not merely when a demo runs.

## Stage 0: Finish the RTOS Bridge

Use the current STM32F746G-DISCO Telemetry Dashboard to reinforce:

- task ownership and message passing
- ISR deferral
- mutexes and priority inversion
- queue sizing and backpressure
- stack measurement and failure hooks
- observability under load

Do one selective Zephyr port:

- port an ISR-to-consumer or producer-consumer lab
- use a GPIO devicetree alias
- inspect Kconfig and the generated build artifacts
- trace application call -> Zephyr API -> device object -> driver implementation

Exit test: explain which ideas transfer to Linux and which MCU assumptions stop
being valid once processes, virtual memory, privilege separation, and a larger
kernel exist.

## Stage 1: Linux Userspace Foundations

Learn the boundary first. A Linux driver exists to serve kernel subsystems and
userspace contracts; it is not a bare-metal peripheral driver with different
function names.

Topics:

- ELF files, sections, symbols, static vs dynamic linking
- processes, threads, virtual address spaces, and privilege levels
- libc wrappers and syscalls
- file descriptors and the "everything is a file" approximation
- blocking I/O, `poll()`, `select()`, `epoll()`, and signals
- pthread mutexes, condition variables, atomics, and memory ordering basics
- `/proc`, `/sys`, `/dev`, udev, permissions, and capabilities
- terminal tools: `gcc`, `make`, `gdb`, `strace`, `ltrace`, `readelf`,
  `objdump`, `nm`, `ldd`, `perf`

Labs: complete Linux Labs 01-04.

Embedded comparison: replace the mental model of "main loop plus ISRs" with
"independent protected processes entering the kernel through controlled
interfaces."

## Stage 2: Kernel Internals and Modules

Topics:

- kernel source tree and Kbuild
- loadable modules, metadata, parameters, init, and cleanup
- kernel logs and dynamic debug
- process context, hard IRQ context, softirqs, threaded IRQs, and workqueues
- kernel threads, scheduling, preemption, and sleepability
- user/kernel address separation and safe data copying
- allocation contexts and basic slab allocator concepts
- locking overview: mutexes, spinlocks, atomics, completions, and wait queues
- lifetime management, reference counts, and reverse-order cleanup
- QEMU-based test environment and GDB workflow

Labs: complete Linux Labs 05-07.

Critical question for every kernel API: can this call sleep, and what execution
context am I in?

## Stage 3: Driver Core

Topics:

- file operations and character drivers
- major/minor numbers, `cdev`, and device nodes
- blocking reads, wait queues, and `poll()`
- platform devices and platform drivers
- devicetree nodes, `compatible`, properties, resources, and matching
- probe deferral and managed resource APIs
- MMIO helpers and ordering concerns
- interrupts, threaded handlers, workqueues, and tasklets only when maintaining
  older code
- sysfs only for appropriate configuration or status attributes
- debugfs for development-only visibility

Labs: complete Linux Labs 08-11.

Embedded comparison: a Linux driver's `probe()` is closer to controlled
resource discovery and registration than to your entire STM32 peripheral init
function.

## Stage 4: Bus Driver and Embedded Linux Integration

Topics:

- I2C and SPI client-driver structure
- GPIO descriptors, pin control, clocks, regulators, and resets
- regmap where appropriate
- devicetree bindings and YAML schema validation
- userspace API choices: subsystem API, character device, input, IIO, hwmon,
  network, TTY, or another established subsystem
- root filesystem basics, cross compilation, boot logs, and deployment
- kernel configuration fragments and reproducible builds

Lab: complete Linux Lab 12.

Rule: use an existing kernel subsystem when it fits. A custom character device
is valuable for learning but is often the wrong production interface.

## Stage 5: Capstone

Build a devicetree-described driver with:

- deterministic probe and cleanup paths
- interrupt-driven or event-driven behavior
- blocking userspace access or an appropriate kernel subsystem interface
- `poll()` support where relevant
- focused debug visibility
- a userspace test utility
- test notes covering success, timeout, overload, and removal cases

Good targets:

- GPIO interrupt event device with debouncing
- I2C sensor driver using IIO or hwmon
- SPI peripheral driver with a small userspace diagnostic

## Review Standard

For each milestone, ask Codex to inspect:

- `git diff --stat` and `git diff`
- build warnings
- runtime logs
- your `notes.md`
- concurrency assumptions
- failure-path cleanup
- interface choice

A lab is complete when you can explain why the design is correct, reproduce
the result from a clean build, and describe the first debugging steps for a
failure.

