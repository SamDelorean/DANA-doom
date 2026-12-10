# DANA-doom - Doom for the AlphaSmart Dana, on the Doom8088: Motorola 68000
# Edition core (third_party/doom8088).
# `make`                -> build/dana-doom.bin (copy it as /KERNEL.IMG)
# `make TIMEDEMO=1`     -> runs `-timedemo demo3` at start (benchmark)
# `make SOUND=0`        -> no sound effects
# The WAD (DOOMDANA.WAD) is not built here: see tools/README.md.
CROSS   ?= m68k-linux-gnu-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
DOOM    := third_party/doom8088
TIMEDEMO ?= 0
SOUND   ?= 1

# m68k-linux GCC 13 merges byte accesses into movew even when the address may
# be odd (address error on the 68000): stores (store-merging) and loads like
# p[0] | p[1] << 8 (the bswap pass, part of expensive-optimizations).
BASEFLAGS := -m68000 -mstrict-align -fno-store-merging -fno-expensive-optimizations \
             -ffreestanding -fno-builtin -fno-pic -fno-delete-null-pointer-checks \
             -fno-asynchronous-unwind-tables -fno-tree-loop-distribute-patterns \
             -ffunction-sections -fdata-sections -fomit-frame-pointer -std=gnu99 \
             -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -D__NO_CTYPE
# Doom8088 build options, as for its 4-color CGA version; the sky is light gray.
DOOMDEFS := -DDANA_DOOM -DVIEWWINDOWHEIGHT=160 -DFLAT_SPAN -DFLAT_NUKAGE1_COLOR=65 -DFLAT_SKY_COLOR=0x55 \
            -DWAD_FILE=\"DOOMDANA.WAD\" -DNR_OF_COLORS=4 -DC_ONLY \
            $(if $(filter 1,$(TIMEDEMO)),-DTIMEDEMO) $(if $(filter 0,$(SOUND)),-DNOSOUND)
CFLAGS  := $(BASEFLAGS) -O2 -Isrc -I$(DOOM) $(DOOMDEFS)
LDFLAGS := -nostdlib -static -Wl,-T,src/link.ld -Wl,--build-id=none -Wl,--gc-sections

ENGINE := am_map d_items d_main f_finale f_lib g_game hu_stuff i_audio info m_cheat \
          m_menu m_random p_doors p_enemy p_enemy2 p_floor p_inter p_lights p_map \
          p_maputl p_mobj p_plats p_pspr p_setup p_sight p_spec p_switch p_telept \
          p_tick p_user r_data r_draw r_plane r_sky r_things s_sound sounds st_pal \
          st_stuff tables v_video w_wad wi_lib wi_stuff z_bmallo z_zone
PLATFORM := i_dana i_danav i_danast dana_hw sdcard panel libc libgcc
OBJS := build/start.o $(PLATFORM:%=build/%.o) $(ENGINE:%=build/doom/%.o)

all: build/dana-doom.bin

build build/doom:
	mkdir -p $@

build/doom/%.o: $(DOOM)/%.c | build/doom
	$(CC) $(CFLAGS) -w -c $< -o $@

build/%.o: src/%.c src/dana.h src/hw.h | build
	$(CC) $(CFLAGS) -Wall -c $< -o $@

build/start.o: src/start.S | build
	$(CC) -m68000 -c $< -o $@

build/dana-doom.elf: $(OBJS) src/link.ld
	$(CC) $(CFLAGS) $(LDFLAGS) -Wl,-Map,build/dana-doom.map $(OBJS) -lgcc -o $@

# kernel.img: flat image that DanaRun loads from the card (256 KB max).
build/dana-doom.bin: build/dana-doom.elf
	$(OBJCOPY) -O binary $< $@
	@size=$$(stat -c %s $@); echo "$@: $$size bytes"; \
	  test $$size -le 262144 || { echo "$@ is larger than 256 KB"; exit 1; }

# SD card image (64 MiB, MBR/FAT16) for DanaRun: /KERNEL.IMG, /DOOMDANA.WAD
# (if WAD= is given) and /PALM/LAUNCHER/DANARUN.PRC.
# Uses tools/make_dana_boot_sd.py from DANA-emu.
DANA_EMU ?= ../DANA-emu
WAD ?=
DANARUN_URL := https://raw.githubusercontent.com/davidgiven/emutos/9c42ef0f2c2fa9d1e217fced9da68901b2326e8b/tools/danarun/danarun.prc
build/danarun.prc: | build
	curl -fsSL -o $@ $(DANARUN_URL)
	test "$$( (printf 'blob %d\0' $$(stat -c%s $@); cat $@) | sha1sum | cut -d' ' -f1)" = 37bb786229b6aafa0965750291b52b50e66f2d76

sd: build/dana-doom.bin build/danarun.prc
	python3 -I $(DANA_EMU)/tools/make_dana_boot_sd.py build/DANADOOM.img DANADOOM \
	  build/dana-doom.bin=/KERNEL.IMG build/danarun.prc=/PALM/LAUNCHER/DANARUN.PRC \
	  $(if $(WAD),$(WAD)=/DOOMDANA.WAD)
	@echo "build/DANADOOM.img ready"

# Side bands of the screen (Pillow + DejaVu fonts).
assets:
	python3 -I tools/genpanel.py --png docs > src/panel_assets.h

clean:
	rm -rf build/*.o build/doom build/*.elf build/*.bin build/*.map build/*.img

.PHONY: all sd assets clean
