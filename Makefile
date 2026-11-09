# PS5GreenApple - macOS Sonoma-style desktop environment for PS5
#
# Targets:
#   make        - build ps5greenapple.elf with ps5-payload-sdk (PS5)
#   make host   - build the headless dump binary for the host (testing)
#   make shots  - run the screenshot script and render PNGs into shots/
#   make clean
#
# PS5 prerequisites:
#   export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
#   SDL2 for PS5 must be installed into the SDK (see docs/INSTALL.md).

PS5_HOST ?= ps5
PS5_PORT ?= 9021

# Optional local settings (PS5_HOST, PS5_PORT, ...): copy .env.example to
# .env - same KEY=VALUE convention the ps5-hackintosh project uses.
ifneq (,$(wildcard .env))
include .env
endif

NAME := ps5greenapple
SRC_DIR := src

# ------------------------- PS5 build (default) -------------------------
ifdef PS5_PAYLOAD_SDK
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

CFLAGS  += -O2 -std=gnu11 -Wall -Wextra -Wno-unused-parameter \
	   -D__PS5__ \
	   -I$(SRC_DIR) -Ithird_party \
	   -I$(PS5_PAYLOAD_SDK)/target/include \
	   -I$(PS5_PAYLOAD_SDK)/target/include/SDL2

PS5_SRCS := $(filter-out $(SRC_DIR)/backend_dump.c,$(wildcard $(SRC_DIR)/*.c) $(SRC_DIR)/fonts.S)
PS5_OBJS := $(patsubst $(SRC_DIR)/%.c,build/ps5/%.o,$(filter %.c,$(PS5_SRCS))) \
	    build/ps5/fonts.o

LDFLAGS += -Wl,--allow-shlib-undefined -L$(PS5_PAYLOAD_SDK)/target/lib
# SDL2's PS5 video/keyboard/audio backends pull in IME dialog, USB keyboard,
# system-service and audio-out stubs on top of the core video/pad/user set.
LDLIBS  := -lSDL2 -lSceVideoOut -lSceSysmodule -lSceUserService -lScePad \
	   -lSceImeDialog -lSceKeyboard -lSceSystemService -lSceAudioOut \
	   -lc -lkernel

all: $(NAME).elf

build/ps5:
	@mkdir -p $@

build/ps5/%.o: $(SRC_DIR)/%.c | build/ps5
	$(CC) $(CFLAGS) -c -o $@ $<

build/ps5/%.o: $(SRC_DIR)/%.S | build/ps5
	$(CC) $(CFLAGS) -c -o $@ $<

$(NAME).elf: $(PS5_OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS) $(LDLIBS)

deploy: $(NAME).elf
	$(PS5_DEPLOY) -h $(PS5_HOST) -p $(PS5_PORT) $^

else
all:
	@echo "PS5_PAYLOAD_SDK is undefined - building host target instead."
	@echo "Set PS5_PAYLOAD_SDK to build the PS5 ELF (see docs/INSTALL.md)."
	@$(MAKE) host
endif

# ------------------------- host test build -------------------------
HOST_CC   ?= gcc
HOST_CFLAGS := -O2 -std=gnu11 -Wall -Wextra -Wno-unused-parameter \
	       -I$(SRC_DIR) -Ithird_party

HOST_SRCS := $(filter-out $(SRC_DIR)/backend_sdl2.c,$(wildcard $(SRC_DIR)/*.c) $(SRC_DIR)/fonts.S)

host:
	@mkdir -p build/host
	$(HOST_CC) $(HOST_CFLAGS) -o build/host/$(NAME)-dump $(HOST_SRCS) -lm

# ------------- NEXUS boot-intent unit tests (greapple-v2 Patch 1) -------------
# F17 definition of done: valid write, atomic rename after a simulated
# crash, unwritable dir -> error surfaced, plus the SM-01 contract edges.
nexus-unit:
	@mkdir -p build/host
	$(HOST_CC) $(HOST_CFLAGS) -o build/host/test-nexus-boot \
	        tests/test_nexus_boot.c $(SRC_DIR)/nexus_boot.c $(SRC_DIR)/core.c -lm
	./build/host/test-nexus-boot

# Host preset fixture = the mock boot-USB root. Omarchy is seeded so the
# demo stages a READY flavor; every other flavor shows the honest
# SIMULATED status line (preset missing), exactly like real hardware
# without a staged kernel.
preset-fixture:
	@mkdir -p preset-fixture/linux/omarchy
	: > preset-fixture/linux/omarchy/vmlinuz

# A regular FILE used AS the data dir -> every mkdir inside fails with
# ENOTDIR (even as root), which is how nexus-stage-fail.png is produced.
blocked-fixture:
	: > blocked-fixture

# ------------------------- Windows dump builds (cross) -------------------------
# Cross-compiled from Linux/macOS with mingw-w64 (docs/INSTALL.md has the
# toolchain install lines). Produces a static PE that runs the full desktop
# and renders the screenshot pipeline on Windows. NO_SHELL keeps the Terminal
# builtins while disabling the cmd.exe popen passthrough.
WIN_CC_X64 := x86_64-w64-mingw32-gcc
WIN_CC_X86 := i686-w64-mingw32-gcc
WIN_CFLAGS := -O2 -std=gnu11 -Wall -Wextra -Wno-unused-parameter -DNO_SHELL \
	      -I$(SRC_DIR) -Ithird_party -static
WIN_SRCS   := $(filter-out $(SRC_DIR)/backend_sdl2.c,$(wildcard $(SRC_DIR)/*.c) $(SRC_DIR)/fonts.S)

win-x64:
	@mkdir -p build/x64
	$(WIN_CC_X64) $(WIN_CFLAGS) -o build/x64/$(NAME)-dump.exe $(WIN_SRCS)

win-x86:
	@mkdir -p build/x86
	$(WIN_CC_X86) $(WIN_CFLAGS) -o build/x86/$(NAME)-dump.exe $(WIN_SRCS)

shots: host preset-fixture blocked-fixture
	./build/host/$(NAME)-dump --script scripts/demo-script.txt --outdir shots
	@# Stage A failure shot: the same app pointed at an unwritable data dir
	@# (host-only env override; on PS5 /data is the real shared root).
	NEXUS_DATA_DIR=./blocked-fixture ./build/host/$(NAME)-dump \
	        --script scripts/demo-stage-fail.txt --outdir shots


clean:
	rm -rf build $(NAME).elf shots preset-fixture blocked-fixture

.PHONY: all host nexus-unit preset-fixture blocked-fixture win-x64 win-x86 sim shots icon clean deploy windows windows-x86

# ------------------------- desktop sim (macOS / Linux) -------------------------
# Builds the real SDL2 windowed simulation (backend_sdl2.c) without any PS5
# SDK. Needs SDL2 development files (see docs/INSTALL.md for the full table):
#   macOS:  brew install sdl2     (sdl2-config ships with the formula)
#   Debian/Mint: apt install libsdl2-dev
#   Fedora/Nobara: dnf install sdl2-compat-devel
#   Arch/CachyOS/Omarchy: pacman -S sdl2-compat
SIM_SRCS := $(filter-out $(SRC_DIR)/backend_dump.c,$(wildcard $(SRC_DIR)/*.c) $(SRC_DIR)/fonts.S)

sim:
	@command -v sdl2-config >/dev/null 2>&1 || { \
	        echo "sdl2-config not found - install SDL2 dev files first:"; \
	        echo "  macOS:  brew install sdl2"; \
	        echo "  Debian: apt install libsdl2-dev"; exit 1; }
	@mkdir -p build/sim
	$(HOST_CC) $(shell sdl2-config --cflags) -O2 -std=gnu11 -Wall -Wextra \
	        -Wno-unused-parameter -I$(SRC_DIR) -Ithird_party \
	        -o build/sim/$(NAME)-sim $(SIM_SRCS) $(shell sdl2-config --libs) -lm

# ------------------------- icon0.png (host tool) -------------------------
# Renders the 512x512 homebrew icon with the project's own gfx/font stack.
# No external art assets; output goes to build/icon0.png.
ICON_SRCS := tools/make_icon.c $(SRC_DIR)/gfx.c $(SRC_DIR)/font.c \
	     $(SRC_DIR)/core.c $(SRC_DIR)/fonts.S

icon:
	@mkdir -p build
	$(HOST_CC) $(HOST_CFLAGS) -o build/make_icon $(ICON_SRCS) -lm
	./build/make_icon build/icon0.png

# ------------------------- Windows (mingw-w64) -------------------------
# Builds the SDL2 windowed port as a Windows exe.
#   make windows        -> build/win64/ps5greenapple.exe       (64-bit)
#   make windows-x86    -> build/win32/ps5greenapple-x86.exe   (32-bit)
# Prereqs (msys2): pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-SDL2
# Cross-build from Linux/macOS needs an mingw SDL2 sysroot via WIN_SDL_*.
MINGW_CC       ?= x86_64-w64-mingw32-gcc
MINGW_CFLAGS   := -O2 -std=gnu11 -Wall -Wextra -Wno-unused-parameter \
	          -I$(SRC_DIR) -Ithird_party
WIN_SDL_CFLAGS ?= $(shell pkg-config --cflags sdl2 2>/dev/null)
WIN_SDL_LIBS   ?= $(shell pkg-config --libs sdl2 2>/dev/null || echo -lSDL2)

windows:
	@mkdir -p build/win64
	$(MINGW_CC) $(MINGW_CFLAGS) $(WIN_SDL_CFLAGS) \
	        -o build/win64/ps5greenapple.exe $(SIM_SRCS) $(WIN_SDL_LIBS) -lm

windows-x86:
	@mkdir -p build/win32
	$(MINGW_CC) $(MINGW_CFLAGS) $(WIN_SDL_CFLAGS) \
	        -o build/win32/ps5greenapple-x86.exe $(SIM_SRCS) $(WIN_SDL_LIBS) -lm
