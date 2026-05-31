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
- refreshes debugger-visible task stack high-water marks periodically,
- receives newline-terminated UART CLI commands through a stream buffer,
- publishes the latest telemetry dashboard model to `UiTask`,
- renders the latest values on the board LCD,
- reads touchscreen taps and routes them through the input-event queue.

The app now has a clean button input path:

```text
PI11 EXTI -> direct task notification -> InputTask
InputTask -> one-shot debounce timer -> input_event_t queue -> InputEventTask
```

Each accepted press is published as a structured `input_event_t` queue item.
`InputEventTask` records debugger-visible observations and publishes a toggle
command through the application command queue. Sampling and statistics
processing continue while reporting is paused.

The logging path is:

```text
ProcessingTask --+
                 +--> log message buffer --> LogTask --> UART
CliTask --------+
```

Because the message buffer has multiple producers, a short send-side mutex
protects complete message insertion. `LogTask` remains the only UART owner.

The CLI receive path is:

```text
USART1 RX ISR -> byte callback -> CLI stream buffer -> CliTask
CliTask -> log message buffer -> LogTask -> UART
```

The commands are `help`, `status`, `stacks`, `start`, `stop`, and `rate <ms>`.
The `stacks` command prints the latest task stack high-water marks on demand,
keeping the terminal quiet during normal use. `rate <ms>` changes the
temperature-reporting period within the supported range of 100 to 60000 ms.

State-changing input follows one owner path:

```text
Button -> InputEventTask --+
                          +--> app command queue --> ProcessingTask
CliTask ------------------+
```

`ProcessingTask` owns telemetry-reporting state. CLI and button tasks publish
commands instead of changing that state directly. Commands can carry a numeric
payload, which `rate <ms>` uses for the requested reporting period.

The first UI path is:

```text
ProcessingTask -> one-item ui model overwrite queue -> UiTask
```

`UiTask` records the latest dashboard model for debugger inspection and owns
all LCD drawing calls through the app-local LCD adapter.
The one-item overwrite queue deliberately keeps the newest frame when the
producer runs faster than the consumer. `UiTask` refreshes at a human-facing
500 ms period while telemetry sampling continues every 100 ms.

The LCD shows average, minimum, and maximum temperature, sample count, UART
reporting period, and reporting state. The product app now configures the board
for its 200 MHz PLL clock because the LCD framebuffer SDRAM timing depends on
that normal operating clock.

The first touch path is:

```text
FT5336 over I2C3 -> TouchTask -> input_event_t queue -> InputEventTask
InputEventTask -> app command queue -> ProcessingTask
```

`TouchTask` polls every 50 ms and publishes one structured event on each new
press edge. `InputEventTask` hit-tests the touch coordinates against the LCD
`START` and `STOP` controls and publishes the matching reporting command. Taps
outside the controls are ignored. The physical PI11 button retains its toggle
behavior.

Useful debugger watches:

```text
g_button_press_count
g_button_event_count
g_last_input_event
g_telemetry_reporting_enabled
g_log_message_drop_count
g_cli_rx_byte_count
g_cli_rx_drop_count
g_cli_command_count
g_cli_line_overflow_count
g_last_cli_command
g_app_command_processed_count
g_app_command_drop_count
g_last_app_command
g_telemetry_log_period_ms
g_ui_model
g_ui_model_publish_count
g_ui_model_update_count
g_ui_model_coalesced_count
g_ui_lcd_ready
g_touch_ready
g_touch_press_count
g_touch_ignored_count
g_touch_read_error_count
g_last_touch_event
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
