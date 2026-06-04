# Linux Transition Progress

Update this ledger when a lab or milestone changes state. Use:

- `[ ]` not started
- `[-]` in progress
- `[x]` complete

## RTOS Bridge Exit Criteria

- [ ] Verify the FreeRTOS Telemetry Dashboard touch path on hardware.
- [ ] Complete one priority-inversion experiment and explain priority
  inheritance.
- [ ] Explain ISR deferral, queue backpressure, stack measurement, and
  owner-task peripheral access using the current firmware.
- [ ] Port one small concurrency lab to Zephyr.
- [ ] Trace one Zephyr GPIO device from devicetree node to driver API call.

## Linux Foundations

- [x] Lab 01: inspect ELF sections, symbols, dynamic dependencies, and syscalls.
- [ ] Lab 02: implement blocking I/O with `poll()` and compare it with polling
  a peripheral status register in bare metal.
- [ ] Lab 03: build a pthread producer-consumer queue and diagnose one race.
- [ ] Lab 04: explore `/proc`, `/sys`, device nodes, udev events, and permissions.

## Kernel Modules and Debugging

- [ ] Lab 05: build, load, inspect, and unload an out-of-tree hello module.
- [ ] Lab 06: add module parameters, logging, and a deliberate cleanup-path
  failure exercise.
- [ ] Lab 07: debug a module in QEMU using logs, dynamic debug, and GDB.

## Device Drivers

- [ ] Lab 08: implement a character driver with blocking read and `poll()`.
- [ ] Lab 09: expose a platform device through devicetree and bind a driver.
- [ ] Lab 10: add interrupt-driven event delivery and deferred processing.
- [ ] Lab 11: model MMIO access and resource acquisition safely.
- [ ] Lab 12: write a small I2C client driver or a GPIO-backed platform driver.

## Capstone

- [ ] Implement, test, document, and review a devicetree-described platform
  driver with userspace diagnostics.

## Session Notes

Current lab:

```text
Lab 02 candidate: blocking I/O with poll(), or return to RTOS touch-path
hardware verification before continuing Linux labs.
```

Questions or blockers:

```text
None
```
