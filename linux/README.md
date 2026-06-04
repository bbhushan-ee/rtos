# Linux Kernel and Driver Track

This track is the next destination after the focused RTOS bridge. It is written
for an embedded engineer who already understands registers, interrupts,
peripherals, DMA, concurrency hazards, and debugger-driven bring-up.

The goal is not to memorize kernel APIs. The goal is to learn how Linux divides
responsibility between userspace, the kernel core, bus infrastructure, and
device drivers.

## Start Here

- [Linux transition roadmap](../docs/linux-transition-roadmap.md)
- [Progress ledger](progress.md)
- [Linux labs](labs/README.md)

## Working Rules

- Build from the terminal and keep commands in each lab's `notes.md`.
- Make one Git commit per completed lab or coherent milestone.
- Record observations, failures, and fixes, not only successful commands.
- Prefer QEMU or a disposable VM for kernel experiments before touching the
  host kernel.
- Keep userspace probes beside kernel code when they make driver behavior
  easier to test.

## Review Workflow

For each exercise:

1. Create a branch such as `linux/lab-01-elf-and-syscalls`.
2. Put implementation files and a short `notes.md` in the lab directory.
3. Run the lab's verification commands.
4. Update [progress.md](progress.md).
5. Ask Codex to review the diff, test output, and your reasoning notes.

Because this repository is available in the shared workspace, Codex can inspect
your files, build commands, Git diff, and test output directly.

