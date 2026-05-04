# Learning Session Checkpoint

Use this file at the start of a new session to quickly recover the current
learning context.

Last updated: 2026-05-04

## Current Position

Phase: Phase 1 - RTOS Mental Model

Current topic:

- Critical sections and interrupt masking

Current note:

- [RTOS mental model: tasks, scheduler, priority, and blocking](phase-1-rtos-mental-model/rtos-mental-model.md)

Current roadmap entry:

- [Roadmap Phase 1 topics](roadmap.md#phase-1-rtos-mental-model)

## Where We Left Off

We have moved past these Phase 1 topics:

```text
Tasks, threads, context switches, and scheduler states
Preemptive vs cooperative scheduling
Tick-based vs tickless operation
Blocking, polling, yielding, and sleeping
Priority assignment as a design tool
```

The active topic is now:

```text
Critical sections and interrupt masking
```

The matching note already explains:

- Critical sections protect small shared-data updates from interruption.
- Interrupt masking prevents selected interrupts from running during a critical
  section.
- Critical sections must be short and must not contain slow work.
- Use them for tiny read-modify-write operations, not whole workflows.

The current exercise from the roadmap is still the active next checkpoint:

```text
Mark the smallest critical section needed to protect a shared counter updated by
a task and an ISR.
```

## Next Move

1. Reopen the current note.
2. Review the critical sections and interrupt masking section.
3. Complete the shared-counter critical section exercise.
4. Add any clarifying questions and answers back into the current note.
5. Then move to the next roadmap topic: ISR-to-task handoff patterns.

## Session Rules

- Start each session by reading this file first.
- Then read the active roadmap section and matching note.
- Update this file whenever the current topic changes.
- Keep this file short: it should say where we are, what matters, and what to do
  next.
