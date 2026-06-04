# Lab 01 Notes

## Environment

```text
Distribution: Ubuntu 24.04 family
Kernel: Linux 6.17.0-29-generic
Compiler: gcc 13.3.0
Architecture: x86_64
```

## Observations

### ELF Header and Sections

```text
file reports an ELF 64-bit LSB PIE executable for x86-64.
It is dynamically linked and uses interpreter /lib64/ld-linux-x86-64.so.2.
The binary contains debug_info and is not stripped.

readelf -h reports:
Class: ELF64
Data: little endian
Type: DYN (Position-Independent Executable file)
Machine: x86-64
Entry point address: 0x1160

Important sections that resemble MCU linker-script concepts:
.text    -> executable code
.rodata  -> read-only constants such as string literals
.data    -> initialized writable global/static data
.bss     -> zero-initialized writable global/static data

Linux-specific/dynamic-linking sections visible in this build include:
.interp, .dynsym, .dynstr, .rela.dyn, .rela.plt, .plt, .got, .dynamic
```

### Symbols and Disassembly

```text
nm -n shows _start at 0x1160 and main at 0x1317.
The ELF entry point is _start, not main.

Undefined dynamic symbols include libc functions/wrappers:
__libc_start_main, open, write, close, printf, fprintf, strerror, getpid

Local symbols include:
write_all
message.0 in read-only storage
```

### Dynamic Dependencies

```text
ldd shows the program depends on:
linux-vdso.so.1
libc.so.6
/lib64/ld-linux-x86-64.so.2

This is a dynamically linked program. The dynamic loader maps libc and performs
relocations before main() runs.
```

### PIE vs Non-PIE Build

```text
The Makefile now has an extra comparison target:

make build/syscall_probe_nopie

It builds the same source with:

-no-pie

file output:

build/syscall_probe:
ELF 64-bit LSB pie executable

build/syscall_probe_nopie:
ELF 64-bit LSB executable

readelf -h build/syscall_probe:
Type: DYN (Position-Independent Executable file)
Entry point address: 0x1180

readelf -h build/syscall_probe_nopie:
Type: EXEC (Executable file)
Entry point address: 0x401170

nm -n build/syscall_probe_nopie shows fixed-looking executable addresses:

0000000000401170 T _start
0000000000401256 t write_all
0000000000401324 T main

The default PIE build is relocatable by the loader. The non-PIE build has a
traditional fixed executable layout, though its shared libraries can still be
loaded at randomized addresses.
```

### Syscall Trace

```text
The original /dev/null experiment showed these important calls near the end of
the trace:

getpid()
openat(AT_FDCWD, "/dev/null", O_WRONLY) = 3
write(3, "hello through a file descriptor\n", 32) = 32
write(1, "wrote 32 bytes to fd=3\n", 23) = 23
close(3) = 0

The program was then changed to open a relative path:

open("output.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644)

This creates or opens output.txt in the process's current working directory,
clears any existing contents, and opens it for writing.

After the write_all() version, strace showed:

execve("./build/syscall_probe", ["./build/syscall_probe"], ...) = 0
...
openat(AT_FDCWD, "/etc/ld.so.cache", O_RDONLY|O_CLOEXEC) = 3
openat(AT_FDCWD, "/lib/x86_64-linux-gnu/libc.so.6", O_RDONLY|O_CLOEXEC) = 3
...
getpid() = 7854
openat(AT_FDCWD, "output.txt", O_WRONLY|O_CREAT|O_TRUNC, 0644) = 3
write(3, "hello through a file descriptor\n", 32) = 32
close(3) = 0
write(1, "pid=7854\nwrote 32 bytes to fd=3\n", 32) = 32
exit_group(0)

The two printf() calls were buffered by libc and appeared as one write() to
file descriptor 1 near program exit.
```

## Userspace, libc, and Syscall Boundary

Linux userspace programs normally do not access hardware registers directly.
They ask the kernel to operate on kernel-managed resources through syscalls.

```text
Application C code
    |
    v
libc functions and wrappers: printf(), open(), write(), close()
    |
    v
Linux syscalls: openat, write, close
    |
    v
Linux kernel
    |
    v
filesystem or device-driver implementation
```

`getpid()` requires kernel-managed information because the kernel creates,
tracks, and schedules processes. The PID identifies the calling process in the
kernel's process-management structures.

`printf()` is a higher-level libc function, not a syscall. It formats and
usually buffers text. libc eventually uses a syscall such as `write()` to send
bytes to a kernel-managed resource.

The C `write()` and `close()` calls are libc wrappers around syscalls with
matching names. The C `open()` wrapper may use the more general `openat`
syscall, which is why `strace` shows `openat(...)`.

## File Descriptors

A file descriptor is a process-local integer index for a kernel-managed open
resource. It is not a memory address and it is not reserved for one resource
type. A file descriptor may refer to a regular file, device node, terminal,
pipe, or socket.

Programs normally inherit these descriptors from their parent shell:

```text
0 -> standard input  (stdin)
1 -> standard output (stdout)
2 -> standard error  (stderr)
```

Opening `output.txt` or `/dev/null` normally returns `3` because Linux returns
the lowest available descriptor and `0`, `1`, and `2` are already occupied.
The number `3` is not specifically reserved for files or writes.

Different processes have independent file-descriptor tables. Two terminal
processes can both use descriptors `0`, `1`, and `2`, while those descriptors
refer to different terminal devices.

The program checks whether `open()` returns `-1` because `-1` is not a valid
file descriptor. Continuing after a failure would hide the original error and
later operations could not succeed.

## Buffer Length

The string literal includes both the visible newline and a hidden C null
terminator:

```text
"hello\n" -> 'h' 'e' 'l' 'l' 'o' '\n' '\0'
```

`sizeof(message) - 1U` excludes only the final `\0`. The newline should still be
written.

`write()` needs an explicit byte count because a pointer identifies only the
start of a userspace buffer. It does not describe the buffer length. The buffer
may contain valid `\0` bytes, so the kernel must not search for a C-string
terminator.

## Paths and Permissions

`AT_FDCWD` tells `openat()` to resolve a relative path from the process's
current working directory. It is not relative to the executable file.

```text
"output.txt"        -> relative path in the current working directory
"/output.txt"       -> absolute path directly under the filesystem root
"/dev/null"         -> absolute path to an existing special device node
"build/output.txt"  -> relative path under the build directory
```

`/dev/null` discards bytes written to it. It is not created in the build
directory.

The mode `0644` requests these permissions when creating a file:

```text
              owner     group     others
octal digit   6         4         4
permissions   rw-       r--       r--
```

Permission-bit values:

```text
4 -> read
2 -> write
1 -> execute
```

The final mode may be more restrictive because the process `umask` filters the
requested permissions.

## Robust Writes

`write()` returns `ssize_t`, a signed size type:

```text
-1                        -> failure; inspect errno
0                         -> no progress
0 < result < requested    -> partial write
result == requested       -> all requested bytes written
```

The requested byte count uses unsigned `size_t` because a buffer length cannot
be negative. The return type is signed `ssize_t` because `write()` also needs
to report `-1`.

A single `write(fd, buffer, 8192)` call is not generally limited to one
4096-byte memory page. It may appear as one syscall in `strace`. Robust code
must still handle partial writes by advancing the byte pointer and retrying the
remaining byte count.

If a signal interrupts a syscall before completion, `write()` may return `-1`
with:

```text
errno == EINTR
```

Retry selected errors such as `EINTR`. Do not blindly retry every failure.
Errors such as `EBADF` or `ENOSPC` require a different response.

The current exercise adds `write_all()`. It tracks progress using
`written_count`, retries until all bytes are written, retries after `EINTR`,
rejects a zero-progress result, and reports other failures.

Resource ownership rule: `write_all()` did not open the file descriptor, so it
does not close it. `main()` owns the descriptor and closes it after the helper
returns.

For a small function, a shared cleanup path is reasonable:

```text
write_all() fails -> record failure -> shared close(fd) -> return failure
write_all() works -> print success  -> shared close(fd) -> return success
```

## Answers To Complete Later

The lab questions are now answered below. Keep this section as the evidence
summary for the commands above.

1. Is the binary position-independent, and why is that useful on Linux?

   ```text
   Yes. file reports "pie executable" and readelf -h reports:
   Type: DYN (Position-Independent Executable file)

   PIE lets the loader place the program at a randomized virtual address.
   That supports ASLR and avoids requiring one fixed load address.
   ```

2. Which ELF sections resemble concepts you know from MCU linker scripts?

   ```text
   .text    executable code
   .rodata  read-only constants such as string literals
   .data    initialized writable data
   .bss     zero-initialized writable data
   ```

3. Which syscalls occur before `main()` begins, and why?

   ```text
   execve starts the new program image. Before main(), the dynamic loader and
   libc setup perform calls such as brk, mmap, access, openat, read, pread64,
   fstat, close, arch_prctl, set_tid_address, set_robust_list, rseq, mprotect,
   prlimit64, and munmap.

   These load libc, map memory, configure thread-local storage, apply memory
   protections, and prepare the process runtime before calling main().
   ```

4. Does printf() map to one syscall with the same name?

   ```text
   No. printf() is a libc formatting and buffering function. There is no Linux
   printf syscall. When stdout is flushed, libc emits bytes with write(1, ...).

   Without an explicit fflush(stdout), two printf() calls may appear as one
   write(1, ...) syscall. With fflush(stdout) after the first printf(), strace
   showed two separate write(1, ...) syscalls.
   ```

5. What is the difference between a libc function and a syscall?

   ```text
   A libc function is userspace code. It may format data, buffer data, manage
   runtime state, or wrap a syscall.

   A syscall is the controlled transition from userspace into the Linux kernel.
   strace shows syscalls, not every libc call.

   Examples from this lab:
   printf() -> libc formatting/buffering -> write(1, ...) when flushed
   open()   -> libc wrapper -> openat(...) syscall in this trace
   write()  -> libc wrapper -> write(...) syscall
   close()  -> libc wrapper -> close(...) syscall
   ```

6. Which file descriptors are used by the program?

   ```text
   0 stdin   inherited, not used on the successful path
   1 stdout  printf()/fflush() output
   2 stderr  error reporting path through fprintf(stderr, ...)
   3 output.txt after openat(), used by write_all(), then closed

   fd 3 is not special. It is the lowest available descriptor after stdin,
   stdout, and stderr. The dynamic loader also reused fd 3 before main() for
   files such as /etc/ld.so.cache and libc.so.6, closing it before reuse.
   ```

## Questions or Blockers

```text
Continue step by step. Introduce the theoretical background before new
commands. Include small code and Makefile exercises rather than providing all
implementation code in advance.

Plan a detailed virtual memory topic later. Cover process virtual address
spaces, page tables, MMU translation, demand paging, file-backed mappings,
copy-on-write, shared library page sharing, ASLR, heap/stack growth, mmap,
page faults, permissions, and the MCU fixed-address contrast.
```

## Session Checkpoint: 2026-06-03

Completed:

```text
Syscall boundary, libc wrappers, process-local file descriptors, relative and
absolute paths, AT_FDCWD, O_CREAT, O_TRUNC, file modes, errno, strerror(),
size_t, ssize_t, partial writes, zero-progress handling, and EINTR retries.
```

Current code status:

```text
write_all() builds and works on the normal path.
```

Resume here:

```text
Make main() explicitly return failure when write_all() fails while retaining
the shared close(fd) cleanup path. Use %zu for the size_t success count. Then
review formatting and begin ELF headers.
```
