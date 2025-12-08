PRESET ?= Debug

BUILD_DIR := build/$(PRESET)
ELF := $(BUILD_DIR)/test_uart.elf
BIN := $(BUILD_DIR)/test_uart.bin
HEX := $(BUILD_DIR)/test_uart.hex

FLASH_ADDR := 0x08000000
JOBS ?= $(shell nproc)

.PHONY: all configure build bin hex size flash clean 

all : build 

configure : 
	cmake --preset $(PRESET)

build : 
	cmake --build $(BUILD_DIR) --parallel $(JOBS)

$(BUILD_DIR) : 
	cmake --preset $(PRESET)

bin: build 
	arm-none-eabi-objcopy -O binary $(ELF) $(BIN)


hex: build 
	arm-none-eabi-objcopy -O ihex $(ELF) $(HEX)

size: build 
	arm-none-eabi-size $(ELF)

flash : bin 
	st-flash write $(BIN) $(FLASH_ADDR)

clean : 
	-rm -rf $(BUILD_DIR)
