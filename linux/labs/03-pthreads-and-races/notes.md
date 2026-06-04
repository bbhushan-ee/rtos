# Lab 03 Notes

## Environment

```text
Distribution: Ubuntu 24.04 family
Kernel: Linux 6.17.0-29-generic
Compiler: gcc 13.3.0
Architecture: x86_64
```

## Mental Model

```text
mutex:
  protects shared state so only one thread mutates/observes it at a time

condition variable:
  lets a thread sleep until shared state may have changed

bounded queue:
  fixed-size buffer plus state:
    head
    tail
    count
    done flag
```

RTOS comparison:

```text
FreeRTOS queue:
  storage + mutual exclusion + producer wait + consumer wait are packaged in
  one RTOS object

pthread version:
  storage is explicit
  mutex protection is explicit
  condition variables for not-empty and not-full are explicit
```

## Commands

```sh
make
./build/bounded_queue
make tsan
./build/bounded_queue_tsan
make build/race_counter
./build/race_counter
make build/race_counter_tsan
./build/race_counter_tsan
```

## Observations

### Build And Run

```text
make built build/bounded_queue with:

gcc -std=c11 -Wall -Wextra -Werror -O0 -g -pthread bounded_queue.c -o build/bounded_queue

The program ran successfully. The producer generated items 1 through 16.
The consumer consumed all items and reported:

consumer done, final sum=136

136 is the expected sum:

1 + 2 + ... + 16 = 136
```

### ThreadSanitizer

```text
make tsan built build/bounded_queue_tsan with:

gcc -std=c11 -Wall -Wextra -Werror -O0 -g -pthread -fsanitize=thread bounded_queue.c -o build/bounded_queue_tsan

The ThreadSanitizer binary did not run in this environment:

FATAL: ThreadSanitizer: unexpected memory mapping ...

This is recorded as an environment/tooling limitation for now, not as evidence
of a race in the synchronized queue.
```

### Deliberate Race Demo

```text
race_counter.c is a separate intentionally broken program for ThreadSanitizer.

It has shared global state:

static int g_counter;

Two threads both run:

++g_counter;

without a mutex or atomic operation. This is a data race because ++g_counter is
a read-modify-write sequence:

load g_counter
add 1
store g_counter

The normal binary built successfully:

gcc -std=c11 -Wall -Wextra -Werror -O0 -g -pthread race_counter.c -o build/race_counter

One normal run produced:

counter-a finished
counter-b finished
expected counter=200000
actual counter=200000
race not visible in this run, but the code is still wrong

This is an important race lesson: undefined/racy code may look correct in one
run. Correct output is not proof of correct synchronization.

The ThreadSanitizer binary also built successfully:

gcc -std=c11 -Wall -Wextra -Werror -O0 -g -pthread -fsanitize=thread race_counter.c -o build/race_counter_tsan

Running it in this environment failed with the same tooling limitation:

FATAL: ThreadSanitizer: unexpected memory mapping ...

In an environment where ThreadSanitizer works, race_counter_tsan should report a
data race on g_counter.
```

## Answers To Complete Later

1. Which data is shared between threads?

   ```text
   To be completed.
   ```

2. Which mutex protects that shared data?

   ```text
   To be completed.
   ```

3. Why are there two condition variables?

   ```text
   To be completed.
   ```

4. Why do condition-variable waits use `while`, not `if`?

   ```text
   To be completed.
   ```

5. What is the difference between mutual exclusion and waiting for a state
   change?

   ```text
   To be completed.
   ```

6. How does this compare with a FreeRTOS queue?

   ```text
   To be completed.
   ```
