# Installing PS5GreenApple

This guide covers every supported way to get `ps5greenapple.elf` running on a
jailbroken PS5, from toolchain setup to the final `nc` command.

---

## 0. What you need

- A jailbroken PS5 (any firmware with a working homebrew loader — 3.00 through
  13.60 at the time of writing).
- A loader chain already in place. The two common ones:
  - **etaHEN** (started after your exploit of choice: BD-J, WebKit, or the
    newer kernel chains such as UMTX/Relapse on recent firmwares), or
  - **ps5-payload-dev elfldr**, started through the rudimentary kernel loader
    on port 9020.
- A PC on the same network with `nc` (netcat), or a USB stick for the
  WebKit Autoloader route.
- *(Build only)* Linux/macOS with the ps5-payload-sdk, or just download the
  prebuilt ELF from GitHub Actions artifacts.

Rough time budget, from our own runs (download speed and console
firmware will move these around):

| Step | Time |
|---|---|
| Downloading the release package | seconds |
| `sha256sum -c` verification | seconds |
| Route A — `nc` send to port 9021 | seconds; boot logo a few seconds later |
| Route B — FTP copy to `/data/homebrew/` | under a minute |
| Route C — USB tile, no PC at launch time | one copy, then seconds per launch |
| Building the ELF from source (first time) | toolchain + SDL2 build: plan a coffee; the ELF itself is seconds |

---

## 1. Build the ELF yourself

### 1.1 ps5-payload-sdk

```bash
git clone https://github.com/ps5-payload-dev/sdk ps5-sdk
export PS5_PAYLOAD_SDK=$(pwd)/ps5-sdk
export PATH=$PATH:$PS5_PAYLOAD_SDK/bin
```

The SDK ships `toolchain/prospero.mk`, which the project Makefile includes to
get `CC` and friends. No manual compiler flags are needed.

### 1.2 SDL2 for PS5 (one-time)

PS5GreenApple uses SDL2 for video output and DualSense input. Build the
PS5 SDL port and install it into the SDK's `target/` prefix:

```bash
git clone --recursive https://github.com/ps5-payload-dev/SDL
cd SDL
# official build path: CMake driven by the SDK toolchain environment
source "$PS5_PAYLOAD_SDK/toolchain/prospero.sh"
cmake -DCMAKE_BUILD_TYPE=Release -B build-ps5 -S .
cmake --build build-ps5 --parallel "$(nproc)"
cmake --install build-ps5 --prefix "$PS5_PAYLOAD_SDK/target"
```

Older branches of the port (and the ps5-payload-dev/SDL tree as of some
2.x snapshots) instead ship autotools; in that case `mkdir build && cd
build` followed by `../configure --host=x86_64-pc-freebsd12-elf
--prefix=$PS5_PAYLOAD_SDK/target --disable-shared --enable-static`,
`make` and `make install` is the equivalent.

If your SDL build lands `sdl2.pc` somewhere else, point
`PKG_CONFIG_PATH` at it or add `-I`/`-L` flags to `CFLAGS`/`LDFLAGS` in the
Makefile.

### 1.3 Build

```bash
git clone https://github.com/Blackbatman/PS5GreenApple
cd PS5GreenApple
make                # produces ps5greenapple.elf
```

Useful extras:

```bash
make host           # headless host build (no SDK required)
make sim            # SDL2 windowed desktop sim for macOS/Linux (see table below)
make win-x64        # Windows x64 dump build (mingw-w64)
make win-x86        # Windows x86 dump build (mingw-w64)
make shots          # regenerate all README screenshots from the demo script (21)
make clean
```

#### 1.3.1 Host build dependencies per distro (verified 2026-11)

SDL2 packaging changed in 2024-2025 on several families — `SDL2-devel` is
gone on Fedora 42+ (replaced by `sdl2-compat-devel`), and Arch replaced the
`sdl2` package with `sdl2-compat`. Use the exact names below:

| Distro | Install command | Notes |
|---|---|---|
| Ubuntu 24.04 / Debian 12-13 | `sudo apt install -y build-essential git libsdl2-dev` | also Linux Mint 21/22 (same bases) |
| Fedora 40+ / Nobara | `sudo dnf install -y gcc make git sdl2-compat-devel` | `SDL2-devel` no longer exists; Nobara ships no build tools by default |
| Arch / CachyOS | `sudo pacman -S --needed base-devel git sdl2-compat` | pacman does not resolve the old `sdl2` name — name `sdl2-compat` explicitly |
| Omarchy | `sudo pacman -S --needed sdl2-compat` | `base-devel` + `git` are preinstalled; `omarchy pkg add sdl2-compat` also works |
| openSUSE Tumbleweed | `sudo zypper install gcc make git sdl2-compat-devel` | native `SDL2-devel` no longer packaged |

clang instead of gcc: `clang lld` on every family (Debian: `sudo apt
install clang lld`).

#### 1.3.2 Windows builds (mingw-w64)

The headless desktop builds as a static PE for both architectures
(Terminal builtins work; the `cmd.exe` passthrough is compiled out via
`NO_SHELL`):

```bash
# Debian/Ubuntu: sudo apt install gcc-mingw-w64-x86-64 gcc-mingw-w64-i686
# macOS:         brew install mingw-w64
make win-x64      # -> build/x64/ps5greenapple-dump.exe  (PE32+)
make win-x86      # -> build/x86/ps5greenapple-dump.exe  (PE32)
```

Run from PowerShell/cmd (no MSYS needed):

```powershell
build\x64\ps5greenapple-dump.exe --script scripts/demo-script.txt --outdir shots
```

The Windows build renders the same 21-shot pipeline and writes real PNGs.
The SDL2 *windowed* sim and the PS5 payload are separate targets (SDL2 sim
stays macOS/Linux; the PS5 ELF uses the ps5-payload-sdk toolchain).

#### 1.3.3 Verified toolchain

The ELF shipped with this project was produced with the exact combination
below; other LLVM versions may work but are untested:

| Component         | Version / source                                        |
|-------------------|---------------------------------------------------------|
| ps5-payload-sdk   | v0.44 release zip (Sce stubs, crt1.o, ldscripts)         |
| clang             | 18.1.8 (Debian/Ubuntu `clang-18`)                        |
| ld.lld            | 18.1.8 (Debian/Ubuntu `lld-18`)                          |
| SDL2 (PS5 port)   | built from ps5-payload-dev/SDL via the official CMake    |
|                   | path, installed into the SDK's `target/` prefix          |

Any LLVM 15-23 satisfies the SDK's `prospero-llvm-config` lookup
(`llvm-config-15` ... `llvm-config-23` or `LLVM_CONFIG`). On Debian/Ubuntu,
`apt install clang-18 lld-18 llvm-18` is sufficient; without root, the same
packages can be extracted into a local prefix with
`apt-get download ... && dpkg -x <pkg.deb> ~/llvm18` and picked up through
`LLVM_CONFIG=$HOME/llvm18/usr/lib/llvm-18/bin/llvm-config`.

CI does exactly this on a stock `ubuntu-24.04` runner: it downloads the SDK
release zip, builds the PS5 SDL2 port from source, and links the payload -
no privileged container involved (the official
`ghcr.io/ps5-payload-dev/sdk` image is not anonymously pullable, which used
to break the workflow with "Docker pull failed").

The final link needs these Sce stub libraries (already wired into the
Makefile): `-lSceVideoOut -lSceSysmodule -lSceUserService -lScePad
-lSceImeDialog -lSceKeyboard -lSceSystemService -lc -lkernel`. SDL2 is
linked statically from `libSDL2.a`; the resulting ELF imports ten `.sprx`
system modules (VideoOut, Sysmodule, UserService, Pad, ImeDialog, Keyboard,
SystemService, kernel, SceLibcInternal, SceNet) and nothing else. The PS5
SDL2 port also omits `SDL_NumGameControllers()`, so the backend enumerates
joysticks with `SDL_NumJoysticks()`/`SDL_IsGameController()` instead.

### 1.4 Or skip the build entirely

Every push to the main branch builds `ps5greenapple.elf` in CI
(`.github/workflows/ci.yml`). Download it from the workflow **Artifacts**
section and jump to step 2.

---

## 2. Send it to the PS5

### 2.1 etaHEN ELF loader

1. Run your firmware's exploit, then etaHEN.
2. Open etaHEN's **toolbox** and start the **ELF loader** (it listens on
   TCP **9021**).
3. From your PC:

   ```bash
   nc -q0 <PS5-IP> 9021 < ps5greenapple.elf
   ```

   (macOS/BSD netcat: `nc <PS5-IP> 9021 < ps5greenapple.elf`)

### 2.2 ps5-payload-dev elfldr

If the kernel exploit only exposes the rudimentary loader on **9020**, start
[elfldr](https://github.com/ps5-payload-dev/elfldr) first:

```bash
export PS5_HOST=<PS5-IP>      # or put PS5_HOST=... in a .env file (cp .env.example .env)
wget -q -O - https://github.com/ps5-payload-dev/elfldr/releases/latest/download/elfldr-ps5.elf \
    | nc -q0 $PS5_HOST 9020
```

Then send the payload on **9021**:

```bash
nc -q0 $PS5_HOST 9021 < ps5greenapple.elf
```

The loader stays resident, so you can relaunch the app any time without
re-running the exploit (until reboot).

### 2.3 ps5-payload-websrv (launch from any browser)

1. Start [websrv](https://github.com/ps5-payload-dev/websrv) once:
   ```bash
   wget -q -O - https://github.com/ps5-payload-dev/websrv/releases/latest/download/websrv-ps5.elf \
       | nc -q0 <PS5-IP> 9021
   ```
2. Put the payload where websrv looks for homebrew:
   ```
   /data/homebrew/PS5GreenApple/eboot.elf
   /data/homebrew/PS5GreenApple/sce_sys/icon0.png   (optional 512x512 icon)
   ```
3. Browse to `http://<PS5-IP>:8080/` and click **PS5GreenApple**.
   From the PS5's own WebKit browser use `http://127.0.0.1:8080/`.

#### Diagnosing a black screen

Build the ELF from the source containing the SDL2 startup logging change.
The published v2.1.0 binary predates it. For a foreground launch test with
websrv already running, use its homebrew page at `http://<PS5-IP>:8080/index.html`.

After attempting the launch, retrieve `/data/PS5GreenApple/boot.log` using
your existing file access. Each launch starts a fresh log. The last line
identifies the last SDL call entered or completed. A successful
`SDL_UpdateWindowSurface -> 0` means SDL accepted the first frame update.
If the display is still black at that point, record the launcher and firmware
along with the log for further diagnosis.

### 2.4 WebKit Autoloader tile (no PC on the network)

1. Copy `tile/` from this repo onto a FAT32/exFAT USB stick as
   `PS5/WWW/tile/PS5GreenApple/` and drop `ps5greenapple.elf` next to
   `index.html` (renamed `payload.elf`).
2. Open the PS5 WebKit browser and load the Autoloader host page from the
   stick; pick the tile.
3. Details and file layout: [`tile/README.md`](../tile/README.md).

---

## 3. Data & settings

| Path | Purpose |
|------|---------|
| `/data/PS5GreenApple/settings.ini` | wallpaper, accent, clock options |
| `/data/PS5GreenApple/notes.txt` | TextEdit save target |
| `/data/PS5GreenApple/linux/bzImage` + `initramfs.img` | Linux files detected by Boot Camp |

Settings load at boot; if the directory does not exist the app creates it on
first save.

---

## 4. Troubleshooting

**`nc` connects but nothing happens.**
The ELF loader is not running. Start etaHEN's ELF loader (toolbox) or
ps5-payload-dev/elfldr; confirm with the toolbox status page.

**Payload starts and exits instantly.**
Build a debug variant (`-g -O0`), attach `gdb` via the SDK's debug target, or
check that your SDK version matches the one the payload was built with
(v0.44.x at time of release). Version mismatches between SDL builds are the
most common cause.

**Black screen with audio-less silence.**
The SDL2 port needs the video-out sysmodule; make sure you built SDL from
`ps5-payload-dev/SDL` and linked with `-lSDL2` (the Makefile already does).

**Terminal says `popen failed`.**
Some minimal libc builds disable `popen`. Rebuild with `-DNO_SHELL` to get a
stub that keeps the UI usable and reports the limitation.

**Finder shows `Cannot open /data`.**
You are probably running an older exploit chain without `/data` mounted.
Use the USB favorites (`/mnt/usb0`) instead.

---

## 5. Uninstall

Just don't send the payload — nothing is installed persistently. To wipe
settings: delete `/data/PS5GreenApple/`.
