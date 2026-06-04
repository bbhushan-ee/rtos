#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static int write_all(int fd, const char *buf, size_t count)
{
    size_t written_count = 0;

    while (written_count != count) {
        ssize_t written_now;

        written_now = write(fd, buf + written_count, count - written_count);
        if (written_now == -1) {
            if (errno != EINTR) {
                fprintf(stderr, "write failed: %s\n", strerror(errno));
                return -1;
            }
        } else if (written_now == 0) {
            printf("write system call returned 0\n");
            return -1;
        } else {
            written_count += (size_t)written_now;
        }
    }

    return 0;
}

int main(void)
{
    static const char message[] = "hello through a file descriptor\n";
    int fd;
    int status = 0;

    printf("pid=%ld\n", (long)getpid());
    fflush(stdout);

    fd = open("output.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);

    if (fd == -1) {
        fprintf(stderr, "open failed: %s\n", strerror(errno));
        return 1;
    }

    if (write_all(fd, message, sizeof(message) - 1U) == -1) {
        status = 1;
    } else {
        printf("wrote %zu bytes to fd=%d\n", (sizeof(message) - 1U), fd);
    }

    if (close(fd) == -1) {
        fprintf(stderr, "close failed: %s\n", strerror(errno));
        return 1;
    }

    return status;
}
