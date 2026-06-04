#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/*
 * poll() will wait this many milliseconds before returning with a timeout.
 *
 * A negative timeout would mean "wait forever".
 * A zero timeout would mean "do not wait; just check current readiness".
 */
#define POLL_TIMEOUT_MS 3000

/*
 * Signal handlers run asynchronously: they can interrupt normal code almost
 * anywhere. Use sig_atomic_t for a small flag that can be safely set from a
 * signal handler and later checked by normal program flow.
 */
static volatile sig_atomic_t g_got_sigint;

/*
 * Ctrl-C from a normal terminal sends SIGINT to the foreground process.
 *
 * Do not call printf() here. Most libc functions are not safe to call from a
 * signal handler. Set a flag and let main() do the normal work.
 */
static void handle_sigint(int signo)
{
    (void)signo;
    g_got_sigint = 1;
}

static int install_sigint_handler(void)
{
    struct sigaction action;

    memset(&action, 0, sizeof(action));
    action.sa_handler = handle_sigint;

    if (sigemptyset(&action.sa_mask) == -1) {
        fprintf(stderr, "sigemptyset failed: %s\n", strerror(errno));
        return -1;
    }

    if (sigaction(SIGINT, &action, NULL) == -1) {
        fprintf(stderr, "sigaction failed: %s\n", strerror(errno));
        return -1;
    }

    return 0;
}

/*
 * Small helper for the lab: search the bytes we just read for "quit".
 *
 * read() returns raw bytes, not a C string. The buffer is not automatically
 * null-terminated, and it may contain embedded '\0' bytes. That is why this
 * function uses the byte count returned by read() instead of strlen().
 */
static int buffer_contains_quit(const char *buf, ssize_t count)
{
    static const char quit[] = "quit";
    size_t matched = 0;

    /*
     * Scan byte-by-byte and track how much of "quit" has matched so far.
     * This is intentionally simple; the lab's main focus is poll(), not text
     * parsing.
     */
    for (ssize_t i = 0; i < count; ++i) {
        if (buf[i] == quit[matched]) {
            ++matched;
            if (matched == sizeof(quit) - 1U) {
                return 1;
            }
        } else {
            matched = (buf[i] == quit[0]) ? 1U : 0U;
        }
    }

    return 0;
}

int main(void)
{
    /*
     * struct pollfd describes one file descriptor that poll() should watch.
     *
     * fd:
     *   Which file descriptor to monitor. STDIN_FILENO is fd 0.
     *
     * events:
     *   What the program is interested in. POLLIN means "wake me when this fd
     *   has data available to read".
     *
     * revents:
     *   Result events. The kernel writes this field before poll() returns.
     *   We clear it before each poll() call so every loop iteration starts
     *   with an empty result field.
     */
    struct pollfd stdin_poll = {
        .fd = STDIN_FILENO,
        .events = POLLIN,
        .revents = 0,
    };

    /*
     * read() will copy available stdin bytes into this userspace buffer.
     * The buffer size is the maximum amount this program asks read() to return
     * in one call.
     */
    char buf[128];

    if (install_sigint_handler() == -1) {
        return 1;
    }

    printf("waiting for stdin; type text, 'quit', or press Ctrl-D\n");
    printf("press Ctrl-C to test SIGINT interrupting poll()\n");

    /*
     * Main event loop.
     *
     * Without poll(), a crude program might repeatedly call read() or check a
     * readiness flag in a tight loop. That wastes CPU when no input exists.
     *
     * With poll(), this process can sleep inside the kernel until stdin becomes
     * readable, an error/hangup happens, a signal interrupts the wait, or the
     * timeout expires.
     */
    for (;;) {
        int ready_count;

        /*
         * revents belongs to the kernel's answer from the previous poll() call.
         * Clear it before asking the next question.
         */
        stdin_poll.revents = 0;

        /*
         * poll(fds, nfds, timeout_ms)
         *
         * &stdin_poll:
         *   Address of the first struct pollfd in the array.
         *
         * 1:
         *   Number of entries in that array. We are watching only stdin.
         *
         * POLL_TIMEOUT_MS:
         *   Maximum wait time.
         *
         * Return values:
         *   -1 -> error; inspect errno
         *    0 -> timeout; no fd became ready
         *   >0 -> number of pollfd entries with nonzero revents
         */
        ready_count = poll(&stdin_poll, 1, POLL_TIMEOUT_MS);
        if (ready_count == -1) {
            /*
             * EINTR means a signal interrupted poll() before it could finish.
             * The fd is not necessarily ready or broken. If the signal was
             * SIGINT from Ctrl-C, exit cleanly. Otherwise retry.
             */
            if (errno == EINTR) {
                if (g_got_sigint) {
                    printf("SIGINT received; exiting cleanly\n");
                    return 0;
                }

                continue;
            }

            fprintf(stderr, "poll failed: %s\n", strerror(errno));
            return 1;
        }

        if (ready_count == 0) {
            /*
             * Timeout is not an error. It means the kernel put us to sleep and
             * no monitored event happened before the timeout expired.
             */
            printf("timeout: no stdin data within %d ms\n", POLL_TIMEOUT_MS);
            continue;
        }

        /*
         * From here down, poll() reported at least one event.
         *
         * revents is a bit mask, so multiple bits can be set at the same time.
         * For example, pipe input can produce POLLIN and POLLHUP together:
         * data is readable, and the writer has closed its side of the pipe.
         */

        if ((stdin_poll.revents & POLLNVAL) != 0) {
            /*
             * POLLNVAL means the fd is invalid. This would be like asking the
             * kernel to monitor a descriptor that is not open.
             */
            fprintf(stderr, "stdin is not a valid file descriptor\n");
            return 1;
        }

        if ((stdin_poll.revents & POLLERR) != 0) {
            /*
             * POLLERR means an error condition exists on the fd. The exact
             * meaning depends on what kind of fd this is: terminal, pipe,
             * socket, device node, etc.
             */
            fprintf(stderr, "stdin reported an error event\n");
            return 1;
        }

        if ((stdin_poll.revents & POLLIN) != 0) {
            ssize_t bytes_read;

            /*
             * POLLIN says a read should be able to make progress now.
             *
             * It does not say how many bytes are available, only that the fd is
             * readable according to the kernel.
             */
            bytes_read = read(STDIN_FILENO, buf, sizeof(buf));
            if (bytes_read == -1) {
                /*
                 * read() can also be interrupted by a signal. In this lab we
                 * simply go back to poll() and wait again.
                 */
                if (errno == EINTR) {
                    continue;
                }

                fprintf(stderr, "read failed: %s\n", strerror(errno));
                return 1;
            }

            if (bytes_read == 0) {
                /*
                 * read() returning 0 means EOF for this fd.
                 *
                 * For terminal input, Ctrl-D can produce EOF. For pipe input,
                 * EOF happens after the writer closes the pipe and all buffered
                 * bytes have been consumed.
                 */
                printf("EOF on stdin\n");
                return 0;
            }

            /*
             * bytes_read is the exact number of bytes read() copied into buf.
             * Use that count for all later handling.
             */
            printf("read %zd byte(s): ", bytes_read);
            if (fwrite(buf, 1, (size_t)bytes_read, stdout) !=
                (size_t)bytes_read) {
                fprintf(stderr, "stdout write failed\n");
                return 1;
            }

            /*
             * If the user typed a line in a terminal, the buffer usually ends
             * with '\n'. Pipe input or long reads may not.
             */
            if (buf[bytes_read - 1] != '\n') {
                putchar('\n');
            }

            if (buffer_contains_quit(buf, bytes_read)) {
                printf("quit received\n");
                return 0;
            }

            /*
             * If POLLIN and POLLHUP arrived together, the writer is gone but
             * buffered data may still remain. Do not exit on POLLHUP after a
             * single read; loop back and let poll()/read() drain the fd until
             * read() reports EOF or poll() reports only hangup.
             */
            continue;
        }

        if ((stdin_poll.revents & POLLHUP) != 0) {
            /*
             * POLLHUP means hangup. For a pipe, this usually means the writer
             * closed its end.
             *
             * Important: POLLHUP can arrive together with POLLIN. If both are
             * set, read the available data first, then handle the hangup.
             */
            printf("stdin hangup\n");
            return 0;
        }
    }
}
