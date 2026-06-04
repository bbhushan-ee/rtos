# Linux Labs

Each lab should contain a `README.md`, implementation files, and `notes.md`.
Keep labs small enough to review in one session. Store exact commands and
important output excerpts in `notes.md`.

## Stage A: Userspace Systems Programming

### Lab 01: ELF and Syscalls

Build a small C program manually with `gcc`. Inspect it using `file`, `readelf`,
`objdump`, `nm`, `ldd`, and `strace`.

Reasoning target: distinguish compilation, linking, loading, libc wrappers, and
the kernel syscall boundary.

Start here: [Lab 01 exercise](01-elf-and-syscalls/README.md).

### Lab 02: Blocking I/O

Build a program that waits on a pipe, terminal, or `eventfd` with `poll()`.

Reasoning target: compare busy polling, interrupt-driven bare-metal firmware,
and a process blocked in the kernel scheduler.

### Lab 03: Pthreads and Races

Build a bounded producer-consumer queue with pthreads, mutexes, and condition
variables. Intentionally remove one synchronization point and inspect the
failure with ThreadSanitizer.

Reasoning target: separate mutual exclusion from waiting for a state change.

### Lab 04: Linux Device Discovery

Inspect `/proc`, `/sys`, `/dev`, permissions, and udev events on the Ubuntu
host. Do not modify host configuration.

Reasoning target: understand the user-visible surfaces created by kernel
subsystems and drivers.

## Stage B: Kernel Modules

### Lab 05: Hello Module

Build an out-of-tree module against an installed kernel build tree. Load it
only in a disposable VM or QEMU guest.

Reasoning target: understand Kbuild, module metadata, `modinfo`, kernel logs,
init, and cleanup.

### Lab 06: Parameters and Failure Paths

Add module parameters and an initialization path with multiple acquired
resources. Test cleanup after a deliberate failure.

Reasoning target: practice reverse-order unwinding and kernel error handling.

### Lab 07: QEMU Kernel Debugging

Boot a controlled kernel under QEMU and inspect module behavior using logs,
dynamic debug, and GDB.

Reasoning target: establish a repeatable debugging environment before driver
complexity grows.

## Stage C: Driver Development

### Lab 08: Character Driver

Implement open, release, blocking read, write, and `poll()` support.

Reasoning target: connect userspace file operations to kernel wait queues and
data ownership.

### Lab 09: Platform Driver and Devicetree

Bind a platform driver to a devicetree-described device.

Reasoning target: understand matching, probe, remove, resources, and why
hardware description is separated from driver logic.

### Lab 10: Interrupts and Deferred Work

Add interrupt-driven event delivery with an appropriate deferred-processing
mechanism.

Reasoning target: compare hard IRQ context, threaded IRQs, workqueues, and the
RTOS ISR-to-task handoff model.

### Lab 11: MMIO and Resources

Acquire a memory resource and model register access using kernel MMIO helpers.

Reasoning target: avoid raw-address assumptions and make ownership explicit.

### Lab 12: Small Hardware-Oriented Driver

Implement an I2C client driver or GPIO-backed platform driver depending on the
available target.

Reasoning target: integrate bus discovery, devicetree properties, concurrency,
userspace visibility, and debugging.
