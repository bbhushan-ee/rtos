# Lab 02: Blocking I/O with poll()

## Goal

Build a small Linux userspace program that waits for input readiness with
`poll()` instead of spinning in a busy loop.

## Why This Matters

On bare metal, firmware often polls a status bit or blocks a task on an RTOS
object that an ISR later signals. Linux processes can block inside the kernel
until a file descriptor becomes ready. This lab connects file descriptors,
blocking I/O, scheduler wakeups, and the later driver-facing `poll()` path.

## Build

```sh
cd linux/labs/02-blocking-io-poll
make
./build/poll_stdin
```

Type text and press Enter. Type `quit` or press Ctrl-D to exit.

## Inspect

Run each command and record the important observations in `notes.md`:

```sh
file build/poll_stdin
strace -o build/strace.log ./build/poll_stdin
sed -n '1,160p' build/strace.log
```

For a non-interactive smoke test:

```sh
printf 'hello\nquit\n' | ./build/poll_stdin
```

## Questions

1. What does `poll()` wait for in this program?
2. What is the difference between blocking in `poll()` and busy polling?
3. Which file descriptor is monitored?
4. What does `POLLIN` mean?
5. How does EOF appear when stdin is a pipe?
6. How is this similar to an RTOS task waiting for an ISR-produced event?

## Completion Criteria

- The program builds without warnings.
- The program waits without a busy loop.
- `notes.md` answers the questions using evidence from commands.
- You can explain how this relates to a future Linux driver `poll()` method.
