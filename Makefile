# MSP430G2553 GCC build for the SPI SD card driver demo.
#
# Usage:
#   make                         # build with msp430-elf-gcc
#   make TOOLCHAIN_PREFIX=msp430 # build with older msp430-gcc naming
#   make flash                   # flash with mspdebug, if configured
#   make clean

PROJECT := msp430-spi-sdcard-driver
MCU ?= msp430g2553
TOOLCHAIN_PREFIX ?= msp430-elf

CC := $(TOOLCHAIN_PREFIX)-gcc
OBJCOPY := $(TOOLCHAIN_PREFIX)-objcopy
OBJDUMP := $(TOOLCHAIN_PREFIX)-objdump
SIZE := $(TOOLCHAIN_PREFIX)-size

BUILD_DIR := build
SOURCES := main.c SD.c FAT.c
OBJECTS := $(addprefix $(BUILD_DIR)/,$(SOURCES:.c=.o))
DEPS := $(OBJECTS:.o=.d)

CFLAGS ?= -Os -g3 -std=c99 -Wall -Wextra
CFLAGS += -mmcu=$(MCU) -ffunction-sections -fdata-sections -MMD -MP
CPPFLAGS ?= -I.
LDFLAGS ?=
LDFLAGS += -mmcu=$(MCU) -Wl,-Map=$(BUILD_DIR)/$(PROJECT).map -Wl,--gc-sections

ELF := $(BUILD_DIR)/$(PROJECT).elf
HEX := $(BUILD_DIR)/$(PROJECT).hex
LST := $(BUILD_DIR)/$(PROJECT).lst

.PHONY: all clean size disasm flash

all: $(ELF) $(HEX) size

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

$(HEX): $(ELF)
	$(OBJCOPY) -O ihex $< $@

$(LST): $(ELF)
	$(OBJDUMP) -d -S $< > $@

size: $(ELF)
	$(SIZE) $<

disasm: $(LST)
	@echo "Wrote $(LST)"

# The default driver works with many LaunchPad setups. Override MSPDEBUG_DRIVER
# if your programmer uses a different backend, for example:
#   make flash MSPDEBUG_DRIVER=rf2500
MSPDEBUG ?= mspdebug
MSPDEBUG_DRIVER ?= tilib
flash: $(ELF)
	$(MSPDEBUG) $(MSPDEBUG_DRIVER) "prog $(ELF)"

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPS)
