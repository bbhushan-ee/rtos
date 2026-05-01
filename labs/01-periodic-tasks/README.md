# Lab 01: Periodic Tasks

## Goal

Build multiple periodic tasks and measure timing behavior.

## FreeRTOS Version

Implement tasks using `vTaskDelayUntil`.

Questions:

- How stable is the period at different tick rates?
- What happens when one task takes longer than its period?
- How do priorities change observed jitter?

## Zephyr Version

Implement equivalent threads using Zephyr timing APIs.

Questions:

- How does the Zephyr implementation differ from FreeRTOS?
- What configuration options affect timing behavior?

## Notes

Record board, RTOS version, tick rate, measurement method, and results.
