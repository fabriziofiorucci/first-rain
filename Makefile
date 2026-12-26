# First Rain - build the disk image.
#
#   needs: gcc-m68k-linux-gnu, python3, numpy        (Debian/Ubuntu names)
#   make          -> dist/first-rain.adf
#   make PROFILE=1 -> also records raster timings in prof[]
#   make clean

CROSS   ?= m68k-linux-gnu-
PYTHON  ?= python3
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
CFLAGS  := -m68000 -mstrict-align -O2 -fomit-frame-pointer -ffreestanding -fno-builtin \
           -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables \
           -fno-tree-loop-distribute-patterns -Wall -Wextra -Isrc -Ibuild
ifdef PROFILE
CFLAGS  += -DPROFILE
endif
ASFLAGS := -m68000 -Isrc -Ibuild -Wa,--register-prefix-optional -Wa,--bitwise-or
LDFLAGS := -nostdlib -static -no-pie -Wl,--build-id=none -T src/link.ld

OBJS := $(addprefix build/,start.o column.o main.o game.o world.o video.o panel.o fx.o audio.o disk.o assets.o)
ADF  := dist/first-rain.adf

all: $(ADF)

$(ADF): build/boot.bin build/game.bin tools/mkadf.py
	@mkdir -p dist
	$(PYTHON) tools/mkadf.py build/boot.bin build/game.bin $@

# The image is padded to whole sectors; the boot block needs to know its size.
build/game.bin: build/game.elf
	$(OBJCOPY) -O binary $< $@
	truncate -s %512 $@

build/boot.bin: src/boot.S build/game.bin
	$(CC) $(ASFLAGS) -DIMAGE_SIZE=$$(wc -c < build/game.bin) -c -o build/boot.o $<
	$(OBJCOPY) -O binary -j .text build/boot.o $@

build/game.elf: $(OBJS) src/link.ld
	$(CC) $(LDFLAGS) -Wl,-Map=build/game.map -o $@ $(OBJS)
	@$(CROSS)objdump -d $@ | $(PYTHON) tools/oddcheck.py || (rm -f $@; false)
	@$(CROSS)size $@

build/assets.S build/assets.h &: $(wildcard tools/*.py)
	$(PYTHON) tools/assets.py build

build/%.o: src/%.c $(wildcard src/*.h) build/assets.h
	$(CC) $(CFLAGS) -c -o $@ $<

build/%.o: src/%.S src/config.h build/assets.h
	$(CC) $(ASFLAGS) -c -o $@ $<

build/assets.o: build/assets.S
	$(CC) $(ASFLAGS) -c -o $@ $<

clean:
	rm -rf build

.PHONY: all clean
