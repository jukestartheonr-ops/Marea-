PS5_PAYLOAD_SDK ?= $(HOME)/ps5-payload-sdk
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

CFLAGS  += -Wall -Wextra -Werror -O2 -Iinclude -Isrc -DMAREA_TARGET=\"$(TARGET)\"
LDFLAGS += -Wl,--image-base=0

ELF   := build/$(TARGET).elf
C_SRC := src/common.c src/sha256.c src/autoload.c src/$(TARGET).c

include $(PS5_PAYLOAD_SDK)/toolchain/elf.mk
