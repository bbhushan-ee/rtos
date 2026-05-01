# Lab 07: Watchdog and Health Monitor

## Goal

Design a watchdog strategy that catches stuck tasks without hiding system
failures.

## Experiments

- Healthy tasks update heartbeats.
- One task deadlocks.
- One task runs but misses deadlines.
- One task starves lower-priority work.

## Questions

- Which task is allowed to feed the hardware watchdog?
- How do you prevent a mostly-dead system from still feeding the watchdog?
- What diagnostic state should be saved before reset?
