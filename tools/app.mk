PS5_PAYLOAD_SDK ?= $(HOME)/ps5-payload-sdk
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

CFLAGS  += -Wall -Wextra -Werror -O2 -Iinclude -Isrc
LDFLAGS += -Wl,--image-base=0

APP_TITLE_ID   := MREA00001
APP_NAME       := MAREA
APP_VERSION    := 01.00
APP_ELF        := build/$(TARGET).elf
APP_ASSETS_DIR := build/assets

C_SRC := src/common.c src/sha256.c src/$(TARGET).c

include $(PS5_PAYLOAD_SDK)/toolchain/elf.mk
include $(PS5_PAYLOAD_SDK)/toolchain/app.mk
