# STM32F746G-DISCO FreeRTOS Bring-Up

This is the first hardware-backed FreeRTOS app for the learning repo.

Goal:

```text
Boot STM32F746G-DISCO.
Initialize the local BSP layer.
Start the FreeRTOS scheduler.
Toggle LD1 from a periodic heartbeat task.
Poll the user button from a higher-priority task.
Track task liveness and stack high-water marks from a monitor task.
```

This app is intentionally small. It is the baseline we can extend while learning
task creation, timing, queues, ISR handoff, stack sizing, and failure hooks.

## Build

From the repo root:

```sh
make f746-build
```

If dependencies are not present, the Makefile tells you which path is missing.
The dependency setup is documented in
[tools/setup/stm32f746g-disco-freertos.md](../../../tools/setup/stm32f746g-disco-freertos.md).

## Expected Behavior

- LD1 toggles every 500 ms by default.
- Pressing B1 toggles fast heartbeat mode, changing LD1 to a 100 ms period.
- `g_heartbeat_count`, `g_button_poll_count`, `g_button_press_count`, and
  `g_monitor_count` can be watched in a debugger.
- `g_heartbeat_stack_hwm`, `g_button_stack_hwm`, and `g_monitor_stack_hwm`
  expose each task's stack high-water mark.
- FreeRTOS malloc failure, stack overflow, and assert paths stop in infinite
  loops so they are easy to catch during bring-up.
