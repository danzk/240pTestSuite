# 240p Test Suite for the Sega Naomi, built from the Dreamcast sources.
# Needs KallistiOS built with KOS_SUBARCH="naomi", see README.md

ifneq ($(KOS_SUBARCH),naomi)
$(error Set KOS_SUBARCH="naomi" in environ.sh and build KallistiOS with it)
endif

TARGET	= 240psuite-naomi
DC		= ../Dreamcast/PVR
BUILD	= build

KOS_ROMDISK_DIR = $(BUILD)/romdisk

OPT		= -O3 -Wfatal-errors -Wall -Wextra -fomit-frame-pointer
KOS_CFLAGS += $(OPT) -DDREAMCAST -DNO_FFTW -DNO_DREAMEYE_DISP -Isource

# The functions replaced by source/naomi.c
WRAP	= vid_check_cable vid_set_mode vid_set_mode_ex vid_init vid_shutdown \
		  pvr_init_defaults hardware_sys_mode mie_extract_coin

SRC_DC	= main image font help tests patterns vmodes vmu_print controller \
		  hardware sound vmufs vmu menu
SRC		= naomi pages

OBJS	= $(SRC_DC:%=$(BUILD)/%.o) $(SRC:%=$(BUILD)/%.o)
HEADERS	= $(wildcard $(DC)/*.h source/*.h)

# The files of the Dreamcast romdisk, the pages in help instead of the ones
# with the same name, and the samples for MDFourier that are in the CD there
SAMPLES	= $(DC)/mdf/mdfourier-dac-44100.pcm.gz
ROMDISK	= $(shell find $(DC)/romdisk help -type f) $(SAMPLES)

# The BIOS has its stack below 0x8cc00000 when it starts the program, which is
# loaded at 0x8c020000. This leaves 64kb for it
MAX_SIZE = 12386304

all: $(TARGET).bin

include $(KOS_BASE)/Makefile.rules

$(TARGET).bin: $(TARGET).elf
	kos-objcopy -R .stack -O binary $(TARGET).elf $(BUILD)/$(TARGET).raw
	@test `wc -c < $(BUILD)/$(TARGET).raw` -le $(MAX_SIZE) || \
		{ echo "The program is too large, it would overwrite the stack of the BIOS"; exit 1; }
	$(KOS_BASE)/utils/naomibintool/naomibintool build $@ -d "240P TEST SUITE" \
		-t "240P TEST SUITE" -b $(BUILD)/$(TARGET).raw

$(TARGET).elf: $(OBJS) romdisk.o
	kos-cc -o $@ $(OBJS) romdisk.o $(WRAP:%=-Wl,--wrap=%) -lz -lkmg -lkosutils -lm

$(OBJS): $(HEADERS) Makefile | $(BUILD)

$(BUILD)/%.o: $(DC)/%.c
	kos-cc -c $< -o $@

$(BUILD)/%.o: source/%.c
	kos-cc -c $< -o $@

$(BUILD):
	mkdir -p $@

romdisk.img: $(BUILD)/romdisk.stamp

$(BUILD)/romdisk.stamp: $(ROMDISK) Makefile | $(BUILD)
	rm -rf $(KOS_ROMDISK_DIR)
	cp -R $(DC)/romdisk $(KOS_ROMDISK_DIR)
	mkdir -p $(KOS_ROMDISK_DIR)/mdf
	cp $(SAMPLES) $(KOS_ROMDISK_DIR)/mdf
	cp help/*.txt $(KOS_ROMDISK_DIR)/help
	rm -rf $(KOS_ROMDISK_DIR)/vmu
	tr -d '\r' < help/buttons.sed > $(BUILD)/buttons.sed
	for i in $(KOS_ROMDISK_DIR)/help/*.txt; do \
		tr -d '\r' < $$i | sed -f $(BUILD)/buttons.sed > $(BUILD)/page && mv $(BUILD)/page $$i || exit 1; done
	touch $@

# Sends it to a NetDIMM: make netboot IP=192.168.1.2
netboot: $(TARGET).bin
	$(KOS_BASE)/utils/naominetboot/naominetboot -t $(IP) -x $(TARGET).bin

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).bin romdisk.img romdisk.o

.PHONY: all netboot clean
