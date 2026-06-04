# Lab 02 Notes

## Environment

```text
Distribution: Ubuntu 24.04 family
Kernel: Linux 6.17.0-29-generic
Compiler: gcc 13.3.0
Architecture: x86_64
```

## Mental Model

```text
busy polling:
  userspace repeatedly checks whether work is ready
  CPU time is consumed even when no work exists

blocking poll():
  userspace asks the kernel to sleep this process until a file descriptor has
  an interesting event or a timeout expires
```

Bare-metal/RTOS comparison:

```text
polling a peripheral status bit:
  while (!(UART_SR & RX_READY)) { }

RTOS event wait:
  task blocks on queue/semaphore/notification
  ISR gives event and scheduler wakes the task

Linux poll():
  process blocks in the kernel on a file descriptor
  driver/terminal/pipe readiness wakes the process
```

Signal interruption:

```text
Ctrl-D is EOF on terminal stdin. It is observed as read() returning 0.

Ctrl-C sends SIGINT to the foreground process. By default SIGINT terminates the
process. This lab installs a sigaction() handler so Ctrl-C sets a flag instead.
When SIGINT interrupts poll(), poll() returns -1 with errno == EINTR. The main
loop checks the flag and exits cleanly.
```

## Commands

```sh
make
./build/poll_stdin
printf 'hello\nquit\n' | ./build/poll_stdin
strace -o build/strace.log ./build/poll_stdin
sed -n '1,160p' build/strace.log
```

Interactive SIGINT test:

```sh
./build/poll_stdin
# press Ctrl-C while it is waiting in poll()
```

Expected output:

```text
SIGINT received; exiting cleanly
```

## Observations

### Build And Smoke Test

```text
make built build/poll_stdin with:

gcc -std=c11 -Wall -Wextra -Werror -O0 -g poll_stdin.c -o build/poll_stdin

file reports:

ELF 64-bit LSB pie executable, x86-64, dynamically linked,
interpreter /lib64/ld-linux-x86-64.so.2, with debug_info, not stripped

Pipe smoke test:

printf 'hello\nquit\n' | ./build/poll_stdin

Output:

waiting for stdin; type text, 'quit', or press Ctrl-D
press Ctrl-C to test SIGINT interrupting poll()
read 11 byte(s): hello
quit
quit received
```

### Syscall Trace

```text
For the pipe smoke test under strace, the central syscalls were:

poll([{fd=0, events=POLLIN}], 1, 3000) = 1
    ([{fd=0, revents=POLLIN|POLLHUP}])

read(0, "hello\nquit\n", 128) = 11

write(1, "waiting for stdin; type text, 'q"..., 96) = 96

fd 0 is stdin. Since stdin came from a pipe already containing bytes, poll()
returned immediately. The revents field included POLLIN because bytes could be
read. It also included POLLHUP because the writing side of the pipe had already
closed after printf finished writing the test data.

Important POLLHUP handling rule:

```text
POLLHUP can arrive together with POLLIN. If both are set, read the available
data first. Do not exit after one read only because POLLHUP is present, because
more buffered pipe data may remain than fits in one userspace buffer.

The program loops back after every successful POLLIN read. It exits on hangup
only when a later poll() iteration has no readable data path left, or when
read() returns 0 for EOF.
```

The stdout text was buffered by libc and emitted as one write(1, ...) near
program exit, similar to the printf() buffering behavior from Lab 01.
```

## Answers To Complete Later

1. What does `poll()` wait for in this program?

   ```text
   poll() waits for fd 0, stdin, to become readable with POLLIN. It returns
   early when an event is reported, returns 0 if the 3000 ms timeout expires,
   or returns -1 if an error or signal interruption occurs.
   ```

2. What is the difference between blocking in `poll()` and busy polling?

   ```text
   Busy polling means userspace repeatedly checks whether work is ready and
   consumes CPU even when no work exists.

   Blocking in poll() means the process asks the kernel to sleep it until a
   watched fd becomes ready, a timeout expires, or a signal/error interrupts
   the wait.
   ```

3. Which file descriptor is monitored?

   ```text
   fd 0, stdin, is monitored by this application.
   ```

4. What does `POLLIN` mean?

   ```text
   POLLIN is a readiness event. It means read() should be able to make
   progress on that fd. poll() does not read the data; the program still needs
   to call read() to consume bytes.
   ```

5. How does EOF appear when stdin is a pipe?

   ```text
   EOF is observed when read() returns 0.

   With pipe stdin, poll() may report POLLHUP when the writer closes its end of
   the pipe. POLLHUP does not guarantee that no data remains. It can arrive
   together with POLLIN, so the program should read available data first.

   Our code loops back after every successful POLLIN read so it can drain more
   than one 128-byte chunk. It exits on POLLHUP only when there is no POLLIN
   read path to handle, or exits on EOF when read() returns 0.
   ```

6. How is this similar to an RTOS task waiting for an ISR-produced event?

   ```text
   In an RTOS, a task can block on a queue, semaphore, or direct notification.
   An ISR or producer task gives the event, the scheduler wakes the blocked
   task, and the task consumes the data/event.

   In Linux, the process blocks inside poll() on fd readiness. A terminal,
   pipe, socket, or future device driver reports readiness, the kernel wakes
   the process, and the process calls read() to consume data.
   ```
