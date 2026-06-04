# Lab 01: ELF and Syscalls

## Goal

Build a small Linux userspace program manually and inspect the layers between C
source code and kernel-visible syscalls.

## Why This Matters

On an STM32 bare-metal target, your linker script, vector table, startup code,
and memory map are visible parts of the product. Linux adds an ELF loader,
dynamic linker, libc, virtual memory, and a syscall boundary. This lab makes
those layers concrete before kernel-space work begins.

## Build

```sh
cd linux/labs/01-elf-and-syscalls
make
./build/syscall_probe
```

## Inspect

Run each command and record the important observations in `notes.md`:

```sh
file build/syscall_probe
readelf -h build/syscall_probe
readelf -S build/syscall_probe
nm -n build/syscall_probe
objdump -d build/syscall_probe
ldd build/syscall_probe
strace -o build/strace.log ./build/syscall_probe
sed -n '1,120p' build/strace.log
```

## Questions

1. Is the binary position-independent, and why is that useful on Linux?
2. Which ELF sections resemble concepts you know from MCU linker scripts?
3. Does `printf()` map to one syscall with the same name?
4. Which syscalls happen before `main()` begins?
5. What is the difference between a libc function and a syscall?
6. Which file descriptors are used by the program?

## Completion Criteria

- The program builds without warnings.
- `notes.md` answers the questions using evidence from the commands.
- You can explain the path from `printf()` to a kernel `write()` operation.
- You commit the lab on a focused Git branch.

