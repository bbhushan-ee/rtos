# Lab 03: Producer-Consumer Queue

## Goal

Model a producer that generates data faster than the consumer can process it.

## Scenarios

- Normal load
- Temporary burst
- Sustained overload
- Consumer blocked by lower-level I/O

## Questions

- What queue depth is enough?
- Should the producer block, drop newest data, or drop oldest data?
- How do you expose overload to the rest of the system?
