# 240p Test Suite for the Taito Type X and Type X2 (Windows XP, 32 bits)
#
# Built with the 32-bit MinGW-w64 GCC from MSYS2:
#
#   pacman -S make mingw-w64-i686-gcc mingw-w64-i686-zlib
#   make            from a "MINGW32" shell, or with /mingw32/bin in the PATH
#
#   make check      shows what Windows version and system files it needs
#   make dist       makes a folder ready to be copied to the games drive
#
# That toolchain uses msvcrt.dll, which every Windows has. Compilers that use
# the UCRT (UCRT64, recent Visual Studio) make programs that XP can't start.

MINGW	?= /mingw32
CC		:= $(MINGW)/bin/gcc
WINDRES	:= $(MINGW)/bin/windres
STRIP	:= $(MINGW)/bin/strip
OBJDUMP	:= $(MINGW)/bin/objdump

BUILD	:= build
DIST	:= dist/240p Test Suite
WII		:= ../Wii/240pSuite

# The compiler needs a writable temporary folder even if none is set
export TMPDIR	:= $(BUILD)/tmp
export TMP		:= $(BUILD)/tmp
export TEMP		:= $(BUILD)/tmp

SOURCES	:= $(filter-out source/help%,$(wildcard source/*.c)) source/help.c deps/jvsio/jvsio_host.c
OBJECTS	:= $(addprefix $(BUILD)/,$(notdir $(SOURCES:.c=.o))) $(BUILD)/resources.o

# Pages that talk about the hardware are here, the rest are the Wii ones
HELP_OWN	:= $(wildcard help/*.txt)
HELP_WII	:= $(addprefix $(WII)/help/,SMPTEColor.txt backlit.txt bleed.txt color601.txt \
				colors.txt convergence.txt diagonal.txt disappear.txt dshadow.txt gray.txt \
				grid224.txt gridscroll.txt hcfr.txt hcfr_menu.txt ire100.txt monoscope.txt \
				passivelag.txt sharpness.txt sound.txt striped.txt)

# _WIN32_WINNT hides everything newer than XP. The stack has to be realigned in
# callbacks, since Windows only keeps it aligned to 4 bytes.
CFLAGS	:= -std=gnu11 -O2 -Wall -Wno-format-truncation -mstackrealign -march=pentium4 -MMD -MP \
			-D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -DNTDDI_VERSION=0x05010000 \
			-I$(BUILD) -Isource
LDFLAGS	:= -mwindows -static -Wl,--subsystem,windows:5.01
LDLIBS	:= -lz -lwinmm -lgdi32

VPATH	:= source:deps/jvsio

.PHONY: all check dist clean

all: $(BUILD)/game.exe

# TTXMulti and the original system both start a program called game.exe
$(BUILD)/game.exe: $(OBJECTS)
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)
	$(STRIP) $@

$(BUILD)/%.o: %.c | $(BUILD)/helpdata.c
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/resources.o: source/resources.rc source/textures.h $(wildcard $(WII)/textures/*.png) $(WII)/data/beep.snd | $(BUILD)/tmp
	$(WINDRES) -Isource --include-dir=$(WII)/textures --include-dir=$(WII)/data $< -o $@

$(BUILD)/tmp:
	mkdir -p $@

$(BUILD)/converthelpfiles.exe: $(WII)/help/converthelpfiles.c | $(BUILD)/tmp
	$(CC) -O2 -w $< -o $@

# The converter writes to the current folder
$(BUILD)/helpdata.c: $(BUILD)/converthelpfiles.exe $(HELP_OWN) $(HELP_WII)
	rm -rf $(BUILD)/help
	mkdir -p $(BUILD)/help
	cp $(HELP_WII) $(HELP_OWN) $(BUILD)/help
	cd $(BUILD)/help && ../converthelpfiles.exe *.txt > /dev/null
	mv $(BUILD)/help/helpdata.h $(BUILD)/help/helpdata.c $(BUILD)

$(BUILD)/help.o: $(BUILD)/helpdata.c

check: $(BUILD)/game.exe
	@$(OBJDUMP) -p $< | grep -E "MajorSubsystemVersion|MinorSubsystemVersion|DLL Name"

dist: $(BUILD)/game.exe
	mkdir -p "$(DIST)/Game" "$(DIST)/TypeXmulti"
	cp launcher/240p.png "$(DIST)"
	cp launcher/config.ini "$(DIST)/TypeXmulti"
	cp $(BUILD)/game.exe $(WII)/sountestfiles/mdfourier-dac-48000.wav "$(DIST)/Game"
	cp README.md "$(DIST)/Game/readme.txt"
	cp ../../LICENSE "$(DIST)/Game/license.txt"
	cp deps/jvsio/LICENSE "$(DIST)/Game/license-jvsio.txt"

clean:
	rm -rf $(BUILD) dist

-include $(wildcard $(BUILD)/*.d)
