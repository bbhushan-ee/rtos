# Lab 03: Pthreads and Races

## Goal

Build a bounded producer-consumer queue using POSIX threads, a mutex, and
condition variables. Then inspect how races appear when synchronization is
removed or weakened.

## Why This Matters

Linux driver work often has multiple execution paths touching shared state:
userspace `read()`/`write()`, interrupt handlers, threaded IRQs, workqueues, and
cleanup paths. This lab makes ownership, mutual exclusion, waiting, wakeups, and
race detection concrete in userspace first.

## Build

```sh
cd linux/labs/03-pthreads-and-races
make
./build/bounded_queue
```

## ThreadSanitizer Build

```sh
make tsan
./build/bounded_queue_tsan
```

## Questions

1. Which data is shared between threads?
2. Which mutex protects that shared data?
3. Why are there two condition variables?
4. Why do condition-variable waits use `while`, not `if`?
5. What is the difference between mutual exclusion and waiting for a state
   change?
6. How does this compare with a FreeRTOS queue?

## Completion Criteria

- The synchronized queue builds and runs cleanly.
- `notes.md` explains the shared state, lock, and wait conditions.
- ThreadSanitizer build runs for the synchronized version.
- A deliberate race experiment is documented before the lab is committed.
