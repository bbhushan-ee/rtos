# STM32F746G-DISCO FreeRTOS Setup

This is the repeatable setup path for the board-backed FreeRTOS exercises.

## Host Tools

Required:

```sh
arm-none-eabi-gcc --version
make --version
git --version
```

Optional but useful:

```sh
openocd --version
STM32_Programmer_CLI --version
```

On Debian/Ubuntu-like systems the usual packages are:

```sh
sudo apt install gcc-arm-none-eabi binutils-arm-none-eabi make git openocd
```

STM32CubeProgrammer is installed separately from ST if you prefer it over
OpenOCD for flashing.

## Fetch Vendor Dependencies

From the repo root:

```sh
mkdir -p external
git clone https://github.com/STMicroelectronics/STM32CubeF7.git external/STM32CubeF7
git clone https://github.com/FreeRTOS/FreeRTOS-Kernel.git external/FreeRTOS-Kernel
git -C external/STM32CubeF7 submodule update --init \
  Drivers/STM32F7xx_HAL_Driver \
  Drivers/CMSIS/Device/ST/STM32F7xx \
  Drivers/BSP/STM32746G-Discovery \
  Drivers/BSP/Components/Common \
  Drivers/BSP/Components/ft5336 \
  Drivers/BSP/Components/rk043fn48h
```

Validated local versions:

```text
STM32CubeF7:        983cdb12
FreeRTOS-Kernel:    a8c9d3515
CMSIS Device F7:    2352e888e821aa0f4fe549bd5ea81d29c67a3222
STM32F7 HAL Driver: 945176251152b59feb26ceed01a43430161113a1
F746G-DISCO BSP:    b639a332a6cbe6884b3d8701d8ca90595c512388
Common BSP:         1e18c5afdf1f5971a35c8e2f88b6a21e5568ed92
FT5336 touch:       8edacf0e2195deceec0c1644ebaadc05fea62b93
RK043FN48H panel:   448cfae87110a37df9e490c48f3e21d12196b5c9
```

These are recorded as a known-good starting point, not a long-term version
policy. Once the board baseline is flashed successfully, pinning exact
dependency commits can become part of the repo workflow.

Expected layout:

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

## Build

From the repo root:

```sh
make f746-print-config
make f746-build
```

The output files are written under:

```text
build/stm32f746g_disco/freertos_bringup/
```

## Flash

With OpenOCD:

```sh
make f746-flash-openocd
```

With STM32CubeProgrammer:

```sh
make f746-flash-stm32cube
```

## First Hardware Check

After flashing:

- LD1 should toggle every 500 ms.
- A debugger watch on `g_alive_counter` should show it increasing once per
  second.
- If the board stops in `vAssertCalled`, `vApplicationMallocFailedHook`, or
  `vApplicationStackOverflowHook`, keep the failure and debug it rather than
  bypassing the hook.
