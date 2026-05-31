# STM32F746G-DISCO Telemetry Dashboard

This is the long-running product app for the FreeRTOS learning track.

Keep `freertos_bringup` as the small known-good baseline. Build new RTOS
concepts here one milestone at a time until this becomes a telemetry dashboard
and data logger.

Product plan:

- [STM32F746G-DISCO product learning plan](../../../docs/stm32f746g-disco-product-plan.md)

## Current Scope

The app currently:

- boots the STM32F746G-DISCO and initializes the local BSP,
- runs a periodic heartbeat task,
- reads the board temperature sensor every 100 ms,
- sends fixed-size samples through a queue,
- computes min, max, and average temperature values,
- sends formatted variable-length log records through a message buffer,
- keeps UART writes owned by `LogTask`,
- logs task stack high-water marks through the same message-buffer path.

The app now has a clean button input path:

```text
PI11 EXTI -> direct task notification -> InputTask
InputTask -> one-shot debounce timer -> input_event_t queue -> InputEventTask
```

Each accepted press is published as a structured `input_event_t` queue item.
`InputEventTask` records debugger-visible observations and toggles periodic
temperature UART reporting through a one-item `telemetry_control_t` queue.
Sampling and statistics processing continue while reporting is paused.

The logging path is:

```text
ProcessingTask --+
                 +--> log message buffer --> LogTask --> UART
HealthTask -----+
```

Because the message buffer has multiple producers, a short send-side mutex
protects complete message insertion. `LogTask` remains the only UART owner.

Useful debugger watches:

```text
g_button_press_count
g_button_event_count
g_last_input_event
g_telemetry_reporting_enabled
g_log_message_drop_count
```

## Build

From the repo root:

```sh
make f746-telemetry-build
```

Flash with OpenOCD:

```sh
make f746-telemetry-flash-openocd
```
