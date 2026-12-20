# POLE POSITION (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince); GNU GPL version 3 or later.
# POLE POSITION (IN 3D) for the PiTrex (Malban's bare-metal environment)
#
#   make PITREX_SDK=/path/to/pitrex-baremetal            (Pi Zero 2, default)
#
# PITREX_SDK is a checkout of https://github.com/malbanGit/pitrex-baremetal
# (its libraries are built on the way if they are missing; in its Rules.mk,
# comment out MAKE_IMAGE and SERIAL_TRANSFER). Needs arm-none-eabi-gcc.

BUILD_FOR ?= zero2
PITREX_SDK ?= ../../../pitrex-baremetal
BASE_DIR := $(abspath $(PITREX_SDK))
TARGET_BASE = pp3d
TARGET = $(TARGET_BASE).img
CORE := ../../core/

include $(BASE_DIR)/Rules.mk

CFLAGS += -I$(CORE) -Wno-unused-result

CORE_SRC := ww3d.c wheels.c intro.c font.c hle_bios.c font5x7.c vxm_vecx.c e6809.c
OBJS := $(BUILD_DIR)main.o $(addprefix $(BUILD_DIR),$(CORE_SRC:.c=.o))

# every object depends on every header of the core (only ww3d.h was
# listed: a change in intro.h, font5x7.h, vxm_vecx.h... left old objects in
# the image)
CORE_H := $(wildcard $(CORE)*.h)

$(BUILD_DIR)main.o: main.c $(CORE_H)
	$(CC) $(CFLAGS) -o $@ -c main.c

$(BUILD_DIR)%.o: $(CORE)%.c $(CORE_H)
	$(CC) $(CFLAGS) -o $@ -c $<

$(TARGET): $(OBJS) $(LIBS_CHECK)
	$(CC) $(CFLAGS) -o $(BUILD_DIR)$(TARGET_BASE).elf.img $(OBJS) $(LIBS)
	$(RM) $(TARGET)
	arm-none-eabi-objcopy $(BUILD_DIR)$(TARGET_BASE).elf.img -O binary $(TARGET)
