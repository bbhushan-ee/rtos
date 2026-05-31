# External Dependencies

This directory is for vendor dependencies that should not be committed to this
learning repository.

Expected layout for the STM32F746G-DISCO FreeRTOS bring-up:

```text
external/
├── FreeRTOS-Kernel/
└── STM32CubeF7/
    └── Drivers/
        ├── CMSIS/Device/ST/STM32F7xx/
        ├── STM32F7xx_HAL_Driver/
        └── BSP/
            ├── STM32746G-Discovery/
            └── Components/
                ├── Common/
                ├── ft5336/
                └── rk043fn48h/
```

See [STM32F746G-DISCO FreeRTOS setup](../tools/setup/stm32f746g-disco-freertos.md)
for fetch and build commands.
