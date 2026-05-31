REPO_ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../../..)

TARGET := stm32f746g_disco_telemetry_dashboard
BUILD_DIR ?= $(REPO_ROOT)/build/stm32f746g_disco/telemetry_dashboard

STM32CUBE_F7_PATH ?= $(REPO_ROOT)/external/STM32CubeF7
FREERTOS_KERNEL_PATH ?= $(REPO_ROOT)/external/FreeRTOS-Kernel

PREFIX ?= arm-none-eabi-
CC := $(PREFIX)gcc
AS := $(PREFIX)gcc
OBJCOPY := $(PREFIX)objcopy
SIZE := $(PREFIX)size

APP_DIR := $(REPO_ROOT)/firmware/apps/telemetry_dashboard
PLATFORM_DIR := $(REPO_ROOT)/firmware/platform/stm32f746g_disco

CMSIS_CORE_DIR := $(STM32CUBE_F7_PATH)/Drivers/CMSIS/Include
CMSIS_DEVICE_DIR := $(STM32CUBE_F7_PATH)/Drivers/CMSIS/Device/ST/STM32F7xx
HAL_DRIVER_DIR := $(STM32CUBE_F7_PATH)/Drivers/STM32F7xx_HAL_Driver
BSP_DISCOVERY_DIR := $(STM32CUBE_F7_PATH)/Drivers/BSP/STM32746G-Discovery
BSP_COMPONENTS_DIR := $(STM32CUBE_F7_PATH)/Drivers/BSP/Components
FREERTOS_PORT_DIR := $(FREERTOS_KERNEL_PATH)/portable/GCC/ARM_CM7/r0p1

LINKER_SCRIPT := $(PLATFORM_DIR)/ld/STM32F746NGHx_FLASH.ld

C_DEFS := \
	-DSTM32F746xx \
	-DUSE_HAL_DRIVER

C_INCLUDES := \
	-I$(APP_DIR)/include \
	-I$(PLATFORM_DIR)/bsp/include \
	-I$(CMSIS_CORE_DIR) \
	-I$(CMSIS_DEVICE_DIR)/Include \
	-I$(HAL_DRIVER_DIR)/Inc \
	-I$(BSP_DISCOVERY_DIR) \
	-I$(FREERTOS_KERNEL_PATH)/include \
	-I$(FREERTOS_PORT_DIR)

CPU_FLAGS := -mcpu=cortex-m7 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=hard
COMMON_FLAGS := $(CPU_FLAGS) -ffunction-sections -fdata-sections -Wall -Wextra -g3 -Og
CFLAGS := $(COMMON_FLAGS) -std=c11 -MMD -MP $(C_DEFS) $(C_INCLUDES)
ASFLAGS := $(COMMON_FLAGS) -x assembler-with-cpp $(C_DEFS) $(C_INCLUDES)
LDFLAGS := $(CPU_FLAGS) -T$(LINKER_SCRIPT) --specs=nano.specs --specs=nosys.specs \
	-Wl,-Map=$(BUILD_DIR)/$(TARGET).map -Wl,--gc-sections -Wl,--print-memory-usage
GDB := $(PREFIX)gdb

C_SOURCES := \
	$(APP_DIR)/src/main.c \
	$(APP_DIR)/src/app_tasks.c \
	$(APP_DIR)/src/app_touch.c \
	$(APP_DIR)/src/app_ui_lcd.c \
	$(APP_DIR)/src/freertos_hooks.c \
	$(APP_DIR)/src/syscalls.c \
	$(APP_DIR)/src/stm32f7xx_it.c \
	$(PLATFORM_DIR)/bsp/src/bsp.c \
	$(PLATFORM_DIR)/system/stm32f7xx_hal_msp.c \
	$(CMSIS_DEVICE_DIR)/Source/Templates/system_stm32f7xx.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_adc.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_cortex.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_dma.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_dma2d.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_flash.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_flash_ex.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_gpio.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_i2c.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_ltdc.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_pwr.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_pwr_ex.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_rcc.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_rcc_ex.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_sdram.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_hal_uart.c \
	$(HAL_DRIVER_DIR)/Src/stm32f7xx_ll_fmc.c \
	$(BSP_DISCOVERY_DIR)/stm32746g_discovery_lcd.c \
	$(BSP_DISCOVERY_DIR)/stm32746g_discovery_sdram.c \
	$(BSP_DISCOVERY_DIR)/stm32746g_discovery_ts.c \
	$(BSP_DISCOVERY_DIR)/stm32746g_discovery.c \
	$(BSP_COMPONENTS_DIR)/ft5336/ft5336.c \
	$(FREERTOS_KERNEL_PATH)/croutine.c \
	$(FREERTOS_KERNEL_PATH)/event_groups.c \
	$(FREERTOS_KERNEL_PATH)/list.c \
	$(FREERTOS_KERNEL_PATH)/queue.c \
	$(FREERTOS_KERNEL_PATH)/stream_buffer.c \
	$(FREERTOS_KERNEL_PATH)/tasks.c \
	$(FREERTOS_KERNEL_PATH)/timers.c \
	$(FREERTOS_KERNEL_PATH)/portable/MemMang/heap_4.c \
	$(FREERTOS_PORT_DIR)/port.c

ASM_SOURCES := \
	$(CMSIS_DEVICE_DIR)/Source/Templates/gcc/startup_stm32f746xx.s

OBJECTS := \
	$(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o))) \
	$(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))

vpath %.c $(sort $(dir $(C_SOURCES)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

.PHONY: all clean check-deps print-config flash-openocd flash-stm32cube debug-openocd debug-gdb

all: check-deps $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).bin

check-deps:
	@test -d "$(STM32CUBE_F7_PATH)" || { echo "Missing STM32CubeF7 at $(STM32CUBE_F7_PATH)"; exit 1; }
	@test -d "$(FREERTOS_KERNEL_PATH)" || { echo "Missing FreeRTOS-Kernel at $(FREERTOS_KERNEL_PATH)"; exit 1; }
	@test -f "$(LINKER_SCRIPT)" || { echo "Missing linker script at $(LINKER_SCRIPT)"; exit 1; }
	@command -v $(CC) >/dev/null || { echo "Missing compiler: $(CC)"; exit 1; }

print-config:
	@echo "REPO_ROOT=$(REPO_ROOT)"
	@echo "BUILD_DIR=$(BUILD_DIR)"
	@echo "STM32CUBE_F7_PATH=$(STM32CUBE_F7_PATH)"
	@echo "FREERTOS_KERNEL_PATH=$(FREERTOS_KERNEL_PATH)"
	@echo "CC=$(CC)"
	@echo "TARGET=$(TARGET)"

$(BUILD_DIR):
	@mkdir -p $@

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.s | $(BUILD_DIR)
	$(AS) $(ASFLAGS) -c $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD_DIR)/$(TARGET).bin: $(BUILD_DIR)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

flash-openocd: all
	openocd -f interface/stlink.cfg -f target/stm32f7x.cfg \
		-c "program $(BUILD_DIR)/$(TARGET).elf verify reset exit"

flash-stm32cube: all
	STM32_Programmer_CLI -c port=SWD -w "$(BUILD_DIR)/$(TARGET).elf" -v -rst

debug-openocd:
	openocd -f interface/stlink.cfg -f target/stm32f7x.cfg

debug-gdb: all
	$(GDB) $(BUILD_DIR)/$(TARGET).elf

clean:
	$(RM) -r $(BUILD_DIR)

-include $(OBJECTS:.o=.d)
