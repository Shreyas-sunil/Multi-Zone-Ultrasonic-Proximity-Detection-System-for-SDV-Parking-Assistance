# ParkAssist_F407 - build with GNU Arm Embedded toolchain (arm-none-eabi-gcc)
#   make            -> build/ParkAssist_F407.elf / .hex / .bin
#   make flash      -> program with st-flash (stlink tools) or STM32_Programmer_CLI
#   make host-test  -> run the CTCC crosstalk simulation on the PC
TARGET  = ParkAssist_F407
BUILD   = build
PREFIX ?= arm-none-eabi-
CC      = $(PREFIX)gcc
AS      = $(PREFIX)gcc -x assembler-with-cpp
CP      = $(PREFIX)objcopy
SZ      = $(PREFIX)size

HAL = Drivers/STM32F4xx_HAL_Driver/Src
RTOS = Middlewares/Third_Party/FreeRTOS/Source

C_SOURCES = \
  $(wildcard Core/Src/*.c) \
  $(wildcard App/Src/*.c) \
  $(HAL)/stm32f4xx_hal.c $(HAL)/stm32f4xx_hal_cortex.c $(HAL)/stm32f4xx_hal_rcc.c \
  $(HAL)/stm32f4xx_hal_rcc_ex.c $(HAL)/stm32f4xx_hal_gpio.c $(HAL)/stm32f4xx_hal_dma.c \
  $(HAL)/stm32f4xx_hal_dma_ex.c $(HAL)/stm32f4xx_hal_pwr.c $(HAL)/stm32f4xx_hal_pwr_ex.c \
  $(HAL)/stm32f4xx_hal_flash.c $(HAL)/stm32f4xx_hal_flash_ex.c $(HAL)/stm32f4xx_hal_tim.c \
  $(HAL)/stm32f4xx_hal_tim_ex.c $(HAL)/stm32f4xx_hal_i2c.c $(HAL)/stm32f4xx_hal_uart.c \
  $(HAL)/stm32f4xx_hal_can.c $(HAL)/stm32f4xx_hal_crc.c $(HAL)/stm32f4xx_hal_rng.c \
  $(HAL)/stm32f4xx_hal_exti.c \
  $(RTOS)/tasks.c $(RTOS)/queue.c $(RTOS)/list.c $(RTOS)/timers.c \
  $(RTOS)/event_groups.c $(RTOS)/stream_buffer.c \
  $(RTOS)/portable/GCC/ARM_CM4F/port.c $(RTOS)/portable/MemMang/heap_4.c

ASM_SOURCES = Core/Startup/startup_stm32f407xx.s

MCU  = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
DEFS = -DUSE_HAL_DRIVER -DSTM32F407xx
INCS = -ICore/Inc -IApp/Inc \
  -IDrivers/STM32F4xx_HAL_Driver/Inc -IDrivers/CMSIS/Device/ST/STM32F4xx/Include \
  -IDrivers/CMSIS/Include -I$(RTOS)/include -I$(RTOS)/portable/GCC/ARM_CM4F

OPT ?= -O2 -g3
CFLAGS  = $(MCU) $(DEFS) $(INCS) $(OPT) -std=gnu11 -Wall -Wextra -Wno-unused-parameter \
          -fdata-sections -ffunction-sections -MMD -MP
ASFLAGS = $(MCU) $(OPT)
LDFLAGS = $(MCU) -specs=nano.specs -specs=nosys.specs -TSTM32F407VGTX_FLASH.ld \
          -Wl,-Map=$(BUILD)/$(TARGET).map,--cref -Wl,--gc-sections -Wl,--print-memory-usage -lc -lm

OBJECTS  = $(addprefix $(BUILD)/,$(C_SOURCES:.c=.o))
OBJECTS += $(addprefix $(BUILD)/,$(ASM_SOURCES:.s=.o))

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).hex $(BUILD)/$(TARGET).bin

$(BUILD)/%.o: %.c Makefile
	@mkdir -p $(dir $@)
	@echo CC $<
	@$(CC) -c $(CFLAGS) $< -o $@

$(BUILD)/%.o: %.s Makefile
	@mkdir -p $(dir $@)
	@echo AS $<
	@$(AS) -c $(ASFLAGS) $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJECTS) STM32F407VGTX_FLASH.ld
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SZ) $@

$(BUILD)/%.hex: $(BUILD)/%.elf
	$(CP) -O ihex $< $@

$(BUILD)/%.bin: $(BUILD)/%.elf
	$(CP) -O binary -S $< $@

flash: $(BUILD)/$(TARGET).bin
	@if command -v st-flash >/dev/null; then st-flash --reset write $< 0x08000000; \
	else STM32_Programmer_CLI -c port=SWD -w $(BUILD)/$(TARGET).hex -v -rst; fi

host-test:
	$(MAKE) -C tools/host_test run

clean:
	rm -rf $(BUILD)

-include $(OBJECTS:.o=.d)
.PHONY: all flash clean host-test
