# Lab 04: Priority Inversion

## Goal

Demonstrate priority inversion and then fix it.

## Task Setup

- Low-priority task holds a shared resource.
- High-priority task waits for that resource.
- Medium-priority task consumes CPU while the high-priority task is blocked.

## Expected Result

Show the failure with an unsuitable primitive, then fix it using a mutex with
priority inheritance.

## Notes

Record traces or timing logs that prove the inversion occurred.
