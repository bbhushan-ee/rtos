#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/stat.h>
#include "bsp.h"

extern char _end;
extern char _estack;

static char *heap_end;

int _close(int file)
{
    (void)file;
    errno = EBADF;
    return -1;
}

int _fstat(int file, struct stat *st)
{
    (void)file;
    st->st_mode = S_IFCHR;
    return 0;
}

int _isatty(int file)
{
    (void)file;
    return 1;
}

int _lseek(int file, int ptr, int dir)
{
    (void)file;
    (void)ptr;
    (void)dir;
    return 0;
}

int _read(int file, char *ptr, int len)
{
    (void)file;
    (void)ptr;
    (void)len;
    return 0;
}

int _write(int file, char *ptr, int len)
{
    (void)file;

    if ((ptr != NULL) && (len > 0) &&
        bsp_log_write((const uint8_t *)ptr, (uint16_t)len)) {
        return len;
    }

    errno = EIO;
    return -1;
}

void *_sbrk(ptrdiff_t incr)
{
    char *previous_heap_end;

    if (heap_end == NULL) {
        heap_end = &_end;
    }

    previous_heap_end = heap_end;

    if ((uintptr_t)(heap_end + incr) > (uintptr_t)&_estack) {
        errno = ENOMEM;
        return (void *)-1;
    }

    heap_end += incr;
    return previous_heap_end;
}
