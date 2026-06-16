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
make build/atomic_counter
./build/atomic_counter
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
race_counter.c started as a separate intentionally broken program for
ThreadSanitizer.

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

counter-b finished
counter-a finished
expected counter=200000
actual counter=137452
lost updates observed

This run made the race visible: some increments were lost because both threads
updated the same shared integer without synchronization. Even if a later run
happens to print 200000, the code is still wrong. Correct output is not proof of
correct synchronization.

The ThreadSanitizer binary also built successfully:

gcc -std=c11 -Wall -Wextra -Werror -O0 -g -pthread -fsanitize=thread race_counter.c -o build/race_counter_tsan

Running it in this environment failed with the same tooling limitation:

FATAL: ThreadSanitizer: unexpected memory mapping ...

In an environment where ThreadSanitizer works, race_counter_tsan should report a
data race on g_counter.
```

### Mutex Fix And Lock Granularity

```text
First fix:

pthread_mutex_lock(&g_count_mutex);
++g_counter;
pthread_mutex_unlock(&g_count_mutex);

This makes the read-modify-write sequence mutually exclusive. It is correct,
but it locks and unlocks once per increment:

2 threads * 100000 increments = 200000 lock/unlock pairs
```

The improved version reduces shared-state access:

```text
Each thread increments a private local_count in its own stack frame.
After the loop, each thread locks once and publishes:

g_counter += local_count;
```

Why this works:

```text
local_count is automatic local state owned by one thread invocation, so it does
not need a mutex.

g_counter is static shared state, so the final addition still needs the mutex.

The design keeps private work outside the critical section and protects only
the shared update.
```

Comparison:

```text
No mutex:
  fast-looking, incorrect, data race, lost updates possible

Mutex around every increment:
  correct, but high lock/unlock overhead and more contention

Local count plus one mutex-protected publish:
  correct, much lower lock overhead, clearer shared-state boundary
```

Current fixed run:

```text
counter-b finished
counter-a finished
expected counter=200000
actual counter=200000
Counter is now protected by the mutex.
```

### C11 Atomic Counter

```text
atomic_counter.c shows a second correct fix for a simple shared counter.

Instead of:
  static int g_counter;

it uses:
  static atomic_int g_counter;

The increment uses:
  atomic_fetch_add_explicit(&g_counter, 1, memory_order_relaxed);
```

The important distinction:

```text
plain ++g_counter:
  load
  add
  store
  other threads can interleave and lose updates

atomic_fetch_add:
  one atomic read-modify-write operation on the atomic object
  other atomic updates to the same object cannot tear or lose each other
```

`memory_order_relaxed` is enough for this counter because the program only
needs atomicity of the counter update. It is not using the counter to publish
or order access to other shared data.

Use a mutex when:

```text
multiple fields must change together
the critical section includes more than one operation
threads must wait for a condition
ownership and invariants are easier to express with a lock
```

Use an atomic counter when:

```text
the shared state is a single simple value
the operation is supported atomically
no larger invariant must be protected
no thread needs to sleep waiting for a state change
```

Lab conclusion:

```text
atomic_counter.c is a good use case for atomics because the shared state is one
simple counter and the required operation is one atomic read-modify-write.

bounded_queue.c is better with a mutex and condition variables because the queue
state spans multiple fields that must stay consistent together, and threads need
to sleep until the queue becomes not-full or not-empty.
```

## Answers

1. Which data is shared between threads?

   ```text
   In bounded_queue.c, the shared data is the single struct bounded_queue
   object passed to both the producer and consumer threads.

   Its shared mutable fields are:
     items[]
     head
     tail
     count
     done

   The pthread synchronization objects are also stored in that shared object:
     mutex
     not_empty
     not_full

   Local variables inside producer_thread() and consumer_thread(), such as item
   and sum, are not shared between threads.
   ```

2. Which mutex protects that shared data?

   ```text
   queue->mutex protects the queue state:
     items[]
     head
     tail
     count
     done

   Every check or update of that state happens while queue->mutex is locked.
   ```

3. Why are there two condition variables?

   ```text
   The producer and consumer wait for different state changes.

   not_full is for producers waiting for free space:
     count < QUEUE_CAPACITY

   not_empty is for consumers waiting for work or shutdown:
     count > 0 || done != 0

   Separate condition variables let the program wake the kind of thread that
   can make progress after a specific state change.
   ```

4. Why do condition-variable waits use `while`, not `if`?

   ```text
   pthread_cond_wait() means "sleep until this state may have changed", not
   "sleep until this state is definitely true".

   A thread can wake because of:
     a real signal
     a broadcast
     a spurious wakeup
     another thread consuming/changing the state first

   The while loop re-checks the protected condition after the mutex is reacquired
   and only continues when the queue state actually allows progress.
   ```

5. What is the difference between mutual exclusion and waiting for a state
   change?

   ```text
   Mutual exclusion is about safe access:
     lock the mutex so only one thread reads or changes shared state at a time

   Waiting is about progress:
     sleep until the shared state may satisfy a condition

   The mutex prevents simultaneous unsafe access. The condition variable avoids
   busy-spinning when the queue is empty or full. They work together, but they
   solve different problems.
   ```

6. How does this compare with a FreeRTOS queue?

   ```text
   A FreeRTOS queue packages the storage, synchronization, blocking, wakeups, and
   timeout behavior into one RTOS object. Application code calls xQueueSend() or
   xQueueReceive() and can block for space or data.

   The pthread version exposes the machinery:
     ring-buffer storage is items[]
     queue indexes are head and tail
     occupancy is count
     mutual exclusion is queue->mutex
     producer waiting is not_full
     consumer waiting is not_empty
     shutdown is done

   The pthread lab makes explicit what an RTOS queue normally hides behind the
   queue API.
   ```
