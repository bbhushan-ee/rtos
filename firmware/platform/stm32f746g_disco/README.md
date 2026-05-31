# STM32F746G-DISCO Platform

This platform layer is intentionally small at first. It gives the learning apps
a stable board API while we build a real BSP over time.

Initial scope:

- GPIO clock setup for LD1.
- LD1 init/on/off/toggle.
- User button input helper.
- Internal temperature sensor helper using ADC1 channel 18 and factory
  calibration constants.
- USART1 logging helper for the ST-LINK virtual COM port.
- Linker script for STM32F746NGHx flash and RAM.
- HAL MSP init hook.

Future BSP growth:

- Board clock tree using HSE/PLL.
- UART or SWO logging.
- Vref compensation for ADC readings if sensor accuracy matters.
- Timer capture/PWM helpers for labs.
- DMA-safe memory notes for Cortex-M7 cache behavior.
- LCD/touch/audio only after core RTOS exercises are stable.

Memory model used by the first linker script:

```text
FLASH: 0x08000000, 1024 KiB
RAM:   0x20000000, 320 KiB
```

Keep DMA experiments away from DTCM until the BSP has explicit memory placement
rules.
