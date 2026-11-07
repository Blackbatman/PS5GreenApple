# PORTS.md — building & running PS5GreenApple everywhere

One C codebase, four platform families. All ports share the same userland
design: SDL2 for video/input, the project's own software rasterizer and font
engine, the `wm.h` window lifecycle and the `apps.h` app registry.

## 1. Jailbroken PS5 (the target platform)

Requirements: [`ps5-payload-sdk`](https://github.com/john-tornblom/ps5-payload-sdk)
(+ its SDL2 installed into `target/`), LLVM/clang 18.

```sh
export PS5_PAYLOAD_SDK=/opt/ps5-sdk
make                       # -> ps5greenapple.elf
```

Load it (FW 3.00–13.60, after the WebKit jailbreak):
- `nc -q0 <PS5-IP> 9021 < ps5greenapple.elf`, or
- FTP/websrv: copy the homebrew package to `/data/homebrew/PS5GreenApple/`, or
- the WebKit Autoloader USB tile (no PC needed) — included in the release's
  homebrew package zip.

## 2. macOS (Apple Silicon **and** Intel)

```sh
brew install sdl2
make sim                   # -> build/sim/ps5greenapple-sim
./build/sim/ps5greenapple-sim
```

Works natively on arm64 (M1–M…) and x86_64 (2018–2020 Intel Macs) — the CI
builds both natively (`macos-sim`, `macos-sim-intel` jobs) and ships a
`lipo`-stitched `ps5greenapple-sim-universal` on every release.

## 3. Windows (x64 and x86)

The Windows port is a native mingw-w64 build of the same SDL2 app:

```sh
# inside msys2 MINGW64 (or MINGW32) shell:
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-SDL2 make pkgconf
make windows               # -> build/win64/ps5greenapple.exe
./build/win64/ps5greenapple.exe
```

32-bit: use the MINGW32 shell and `make windows-x86
MINGW_CC=i686-w64-mingw32-gcc` → `build/win32/ps5greenapple-x86.exe`.

Ship it with `SDL2.dll` next to the exe (copy from `/mingw64/bin/SDL2.dll` —
CI does this for you and zips both). Cross-building from Linux/macOS works
too: `make windows MINGW_CC=x86_64-w64-mingw32-gcc` with an mingw SDL2
sysroot passed via `WIN_SDL_CFLAGS` / `WIN_SDL_LIBS`.

Portability notes (why it compiles on PE):
- `src/fonts.S` has a dedicated PE/COFF branch (`.rdata,"dr"`, no
  `.note.GNU-stack`, underscore decoration on i386).
- `src/sysinfo.c` has a Win32 branch (no `sys/utsname.h`; CPU/RAM via
  `GetEnvironmentVariable`/`GlobalMemoryStatusEx`).
- `src/core.c` uses `_mkdir` under `_WIN32` via `<direct.h>`.

## 4. Linux (any distro, x86_64 and aarch64)

```sh
# Debian/Ubuntu:  sudo apt install build-essential libsdl2-dev
# Fedora:         sudo dnf install gcc make SDL2-devel
# Arch/CachyOS:   sudo pacman -S base-devel sdl2
# Nobara:         ships SDL2 devel by default; use dnf
make sim                   # -> build/sim/ps5greenapple-sim (windowed)
make host                  # -> build/host/ps5greenapple-dump (headless PNG dump)
```

CI builds `ubuntu-24.04` (x86_64) and `ubuntu-24.04-arm` (aarch64) on every
release and publishes `ps5greenapple-sim-arm64` / `ps5greenapple-dump-arm64`.

### Headless screenshot mode (all POSIX ports)

```sh
make shots                 # 22 PNGs into shots/ via the scripted dump backend
```

## 5. What is NOT a port

Consoles other than the PS5 (PS4, Xbox, Switch), mobile, and browsers are not
targets. The PS5 port requires a jailbroken console with an elfldr-compatible
loader on port 9021 — on retail firmware nothing loads, by design of the
platform.
