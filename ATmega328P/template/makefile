# ===================================================================================
# Project Makefile
# ===================================================================================
# Project:  Example for ATmega8/48/88/168/328 (A/P/PA/PB)
# Author:   Stefan Wagner
# Year:     2026
# URL:      https://github.com/wagiminator
# ===================================================================================
# Install toolchain:
#   sudo apt install build-essential gcc-avr avr-libc
#   sudo apt install python3 python3-pip
#   pip install avrprog
#
# Connect an ISP programmer (USBasp or USBtinyISP) to the MCU. Type "make fuses"
# once (new chips) and "make flash" in the command line.
# ===================================================================================

# Files and Folders
TARGET   = firmware
INCLUDE  = include
SOURCE   = src
BIN      = bin
AVRDEV   = avr

# Microcontroller Settings
# DEVICE: atmega8, atmega8a, atmega48, atmega48a, atmega48p, atmega48pa, atmega48pb,
#         atmega88, atmega88a, atmega88p, atmega88pa, atmega88pb, atmega168,
#         atmega168a, atmega168p, atmega168pa, atmega168pb, atmega328, atmega328p,
#         atmega328pb
# F_CPU:  system clock frequency, CLK_SOURCE: frequency of the clock source (internal
#         RC oscillator or crystal), the prescaler is set by CLK_init()
# Fuses:  internal 8MHz RC oscillator, brown-out detection at 2.7V, SPI programming
#         enabled, no bootloader, EEPROM is erased during chip erase
DEVICE  ?= atmega328p
F_CPU    = 8000000
CLKSRC   = 8000000
LFUSE    = 0xE2
ifneq ($(filter atmega8 atmega8a,$(DEVICE)),)
  LFUSE  = 0xA4
  HFUSE  = 0xD9
  EFUSE  =
else ifneq ($(filter atmega328 atmega328p,$(DEVICE)),)
  HFUSE  = 0xD9
  EFUSE  = 0xFD
else ifeq ($(DEVICE),atmega328pb)
  HFUSE  = 0xD9
  EFUSE  = 0xF5
else ifneq ($(filter atmega48%,$(DEVICE)),)
  HFUSE  = 0xDD
  EFUSE  = 0xFF
else
  HFUSE  = 0xDD
  EFUSE  = 0xF9
endif

# Toolchain
PREFIX   = avr
CC       = $(PREFIX)-gcc
OBJCOPY  = $(PREFIX)-objcopy
OBJDUMP  = $(PREFIX)-objdump
OBJSIZE  = $(PREFIX)-size
ISPTOOL  = avrprog -p $(subst atmega,m,$(DEVICE))
CLEAN    = rm -f *.lst *.obj *.cof *.list *.map *.eep.hex *.o *.d

# Compiler Flags
CFLAGS   = -Os -flto -Wall -mmcu=$(DEVICE) -DF_CPU=$(F_CPU) -DCLK_SOURCE=$(CLKSRC)
CFLAGS  += -ffunction-sections -fdata-sections
CFLAGS  += -I$(AVRDEV) -I$(INCLUDE) -I$(SOURCE) -I.
LDFLAGS  = -B$(AVRDEV)/dev/$(DEVICE) -Wl,--gc-sections
CFILES   = $(wildcard ./*.c) $(wildcard $(SOURCE)/*.c) $(wildcard $(SOURCE)/*.S)
FUSES    = -l $(LFUSE) -H $(HFUSE) $(if $(EFUSE),-E $(EFUSE))

.PHONY: help all elf bin hex asm flash fuses clean size removetemp removeelf

# Symbolic Targets
help:
	@echo "Use the following commands:"
	@echo "make all       compile and build $(TARGET).elf/.bin/.hex/.asm"
	@echo "make hex       compile and build $(TARGET).hex"
	@echo "make asm       compile and disassemble to $(TARGET).asm"
	@echo "make bin       compile and build $(TARGET).bin"
	@echo "make flash     compile and upload to MCU"
	@echo "make fuses     write fuses to MCU"
	@echo "make clean     remove all build files"

$(BIN)/$(TARGET).elf: $(CFILES)
	@echo "Building $(BIN)/$(TARGET).elf ..."
	@mkdir -p $(BIN)
	@$(CC) -o $@ $^ $(CFLAGS) $(LDFLAGS)

$(BIN)/$(TARGET).lst: $(BIN)/$(TARGET).elf
	@echo "Building $(BIN)/$(TARGET).lst ..."
	@$(OBJDUMP) -S $^ > $(BIN)/$(TARGET).lst

$(BIN)/$(TARGET).map: $(BIN)/$(TARGET).elf
	@echo "Building $(BIN)/$(TARGET).map ..."
	@$(OBJDUMP) -t $^ > $(BIN)/$(TARGET).map

$(BIN)/$(TARGET).bin: $(BIN)/$(TARGET).elf
	@echo "Building $(BIN)/$(TARGET).bin ..."
	@$(OBJCOPY) -O binary -R .eeprom $< $(BIN)/$(TARGET).bin

$(BIN)/$(TARGET).hex: $(BIN)/$(TARGET).elf
	@echo "Building $(BIN)/$(TARGET).hex ..."
	@$(OBJCOPY) -O ihex -R .eeprom $< $(BIN)/$(TARGET).hex

$(BIN)/$(TARGET).asm: $(BIN)/$(TARGET).elf
	@echo "Disassembling to $(BIN)/$(TARGET).asm ..."
	@$(OBJDUMP) -d $(BIN)/$(TARGET).elf > $(BIN)/$(TARGET).asm

all:	$(BIN)/$(TARGET).lst $(BIN)/$(TARGET).map $(BIN)/$(TARGET).bin $(BIN)/$(TARGET).hex $(BIN)/$(TARGET).asm size

elf:	$(BIN)/$(TARGET).elf removetemp size

bin:	$(BIN)/$(TARGET).bin removetemp size removeelf

hex:	$(BIN)/$(TARGET).hex removetemp size removeelf

asm:	$(BIN)/$(TARGET).asm removetemp size removeelf

flash:	$(BIN)/$(TARGET).hex size removeelf
	@echo "Uploading to $(DEVICE) ..."
	@$(ISPTOOL) -f $(BIN)/$(TARGET).hex

fuses:
	@echo "Writing fuses to $(DEVICE) ..."
	@$(ISPTOOL) -B 10 $(FUSES)

clean:
	@echo "Cleaning all up ..."
	@$(CLEAN)
	@rm -f $(BIN)/$(TARGET).elf $(BIN)/$(TARGET).lst $(BIN)/$(TARGET).map $(BIN)/$(TARGET).bin $(BIN)/$(TARGET).hex $(BIN)/$(TARGET).asm

size:
	@echo "------------------"
	@echo "FLASH: $(shell $(OBJSIZE) -d $(BIN)/$(TARGET).elf | awk '/[0-9]/ {print $$1 + $$2}') bytes"
	@echo "SRAM:  $(shell $(OBJSIZE) -d $(BIN)/$(TARGET).elf | awk '/[0-9]/ {print $$2 + $$3}') bytes"
	@echo "------------------"

removetemp:
	@echo "Removing temporary files ..."
	@$(CLEAN)

removeelf:
	@echo "Removing $(BIN)/$(TARGET).elf ..."
	@rm -f $(BIN)/$(TARGET).elf
