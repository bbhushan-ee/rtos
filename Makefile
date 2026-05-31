.PHONY: help \
	f746-build f746-clean f746-print-config f746-flash-openocd f746-flash-stm32cube \
	f746-telemetry-build f746-telemetry-clean f746-telemetry-print-config \
	f746-telemetry-flash-openocd f746-telemetry-flash-stm32cube

F746_APP_MAKE := firmware/apps/freertos_bringup/Makefile
F746_TELEMETRY_MAKE := firmware/apps/telemetry_dashboard/Makefile

help:
	@echo "Targets:"
	@echo "  f746-print-config     Show STM32F746G-DISCO FreeRTOS build paths"
	@echo "  f746-build            Build the STM32F746G-DISCO FreeRTOS bring-up app"
	@echo "  f746-clean            Remove the STM32F746G-DISCO bring-up build"
	@echo "  f746-flash-openocd    Flash with OpenOCD"
	@echo "  f746-flash-stm32cube  Flash with STM32CubeProgrammer CLI"
	@echo "  f746-telemetry-print-config     Show telemetry dashboard build paths"
	@echo "  f746-telemetry-build            Build the telemetry dashboard app"
	@echo "  f746-telemetry-clean            Remove the telemetry dashboard build"
	@echo "  f746-telemetry-flash-openocd    Flash telemetry dashboard with OpenOCD"
	@echo "  f746-telemetry-flash-stm32cube  Flash telemetry dashboard with STM32CubeProgrammer CLI"

f746-print-config:
	$(MAKE) -f $(F746_APP_MAKE) print-config

f746-build:
	$(MAKE) -f $(F746_APP_MAKE) all

f746-clean:
	$(MAKE) -f $(F746_APP_MAKE) clean

f746-flash-openocd:
	$(MAKE) -f $(F746_APP_MAKE) flash-openocd

f746-flash-stm32cube:
	$(MAKE) -f $(F746_APP_MAKE) flash-stm32cube

f746-telemetry-print-config:
	$(MAKE) -f $(F746_TELEMETRY_MAKE) print-config

f746-telemetry-build:
	$(MAKE) -f $(F746_TELEMETRY_MAKE) all

f746-telemetry-clean:
	$(MAKE) -f $(F746_TELEMETRY_MAKE) clean

f746-telemetry-flash-openocd:
	$(MAKE) -f $(F746_TELEMETRY_MAKE) flash-openocd

f746-telemetry-flash-stm32cube:
	$(MAKE) -f $(F746_TELEMETRY_MAKE) flash-stm32cube
