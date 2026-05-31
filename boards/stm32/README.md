# STM32 Boards

Record STM32-specific setup here.

## Active Board: STM32F746G-DISCO

- Board name: STM32F746G-DISCO / 32F746GDISCOVERY
- MCU: STM32F746NGH6, Cortex-M7
- Debug probe: embedded ST-LINK/V2-1 over USB
- Flash: 1024 KiB internal flash
- RAM used by first linker script: 320 KiB at `0x20000000`
- LED: LD1, GPIOI pin 1
- Button: B1 user button, GPIOI pin 11
- UART/logging: not enabled yet; start with SWD debugger watch variables, then
  add UART or SWO as an explicit BSP exercise.

Host visibility:

- Board is visible from the host with `lsusb`.
- Codex can see the board when USB commands are run outside the sandbox:
  `0483:374b STMicroelectronics ST-LINK/V2.1`.
- ST-LINK virtual COM port is visible as `/dev/ttyACM0`. Use
  `ls -l /dev/serial/by-id/` to discover the stable device path on a host.
- Flash/debug tools: `openocd` is installed at `/usr/bin/openocd`; `st-info`
  and `STM32_Programmer_CLI` are not currently on PATH.

Bring-up status:

- 2026-05-16: `freertos_bringup` flashed successfully with OpenOCD from the host
  terminal.
- Observed result: green LED on the back of the board toggles.
- Debugger watch on `g_alive_counter` is still optional/unconfirmed.

## Repo Firmware Target

- Bring-up app: [freertos_bringup](../../firmware/apps/freertos_bringup/README.md)
- Platform layer: [stm32f746g_disco](../../firmware/platform/stm32f746g_disco/README.md)
- Setup: [STM32F746G-DISCO FreeRTOS setup](../../tools/setup/stm32f746g-disco-freertos.md)
- Product learning plan:
  [Telemetry Dashboard and Data Logger](../../docs/stm32f746g-disco-product-plan.md)

Build from the repo root:

```sh
make f746-build
```

Flash with OpenOCD:

```sh
make f746-flash-openocd
```

Flash with STM32CubeProgrammer:

```sh
make f746-flash-stm32cube
```

## FreeRTOS Notes

- Startup source: `external/STM32CubeF7/Drivers/CMSIS/Device/ST/STM32F7xx/Source/Templates/gcc/startup_stm32f746xx.s`
- HAL/LL usage: HAL only for first bring-up, with a thin local BSP wrapper.
- SysTick ownership: FreeRTOS owns the scheduler tick after
  `vTaskStartScheduler()`. The local `SysTick_Handler` also increments the HAL
  tick.
- Interrupt priority grouping: use 4 priority bits and keep FreeRTOS API-calling
  ISRs at or below `configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`.
- First clock policy: stay on reset HSI for baseline RTOS bring-up; move HSE/PLL
  setup into the BSP once the scheduler baseline is proven.

## Zephyr Notes

- Zephyr board name:
- Overlay files:
- Supported peripherals:
