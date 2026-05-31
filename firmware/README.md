# Firmware Workspace

This directory contains buildable firmware used by the learning labs.

The first target is the STM32F746G-DISCO FreeRTOS bring-up app:

```text
firmware/
├── apps/
│   └── freertos_bringup/          First board-backed FreeRTOS app
└── platform/
    └── stm32f746g_disco/          Board platform, linker, and BSP layer
```

## Dependency Model

Vendor code is intentionally kept outside git:

```text
external/STM32CubeF7/
external/FreeRTOS-Kernel/
```

The application Makefile reads those paths through these variables:

```text
STM32CUBE_F7_PATH
FREERTOS_KERNEL_PATH
```

Defaults point to the `external/` directory at the repo root.

## Build

From the repo root:

```sh
make f746-print-config
make f746-build
```

Or call the app Makefile directly:

```sh
make -f firmware/apps/freertos_bringup/Makefile all
```

## Flash

After building:

```sh
make f746-flash-openocd
```

or:

```sh
make f746-flash-stm32cube
```

The flash tools are optional repo dependencies; see
[setup notes](../tools/setup/stm32f746g-disco-freertos.md).
