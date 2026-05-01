# Lab 02: ISR to Task Handoff

## Goal

Move interrupt events into task or thread context without doing heavy work in
the ISR.

## FreeRTOS Version

Implement at least two variants:

- Binary semaphore from ISR
- Direct-to-task notification from ISR

Optional variants:

- Queue from ISR
- Stream buffer from ISR

## Zephyr Version

Implement equivalent behavior using Zephyr synchronization or work queues.

## Notes

Compare latency, code complexity, and data ownership.
