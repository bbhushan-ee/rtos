# Lab 06: Stack and Heap Failure Modes

## Goal

Create controlled failures so you know what they look like before they happen
in real products.

## Experiments

- Undersized task stack
- Recursive call or large local buffer
- Queue allocation failure
- Excess task creation

## Required Instrumentation

- Stack high-water mark logging
- Assertion handling
- Allocation failure hook or equivalent
- Fault handler notes
