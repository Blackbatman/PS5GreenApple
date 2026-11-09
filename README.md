<div align="center">

# PS5GreenApple

**A macOS Sonoma–style desktop environment for jailbroken PlayStation 5 consoles**

Native SDL2 homebrew · pure-software renderer · FW 3.00 – 13.60 · built with [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk)

![Screenshots](screenshots/02-desktop.png)

[![CI](https://github.com/Blackbatman/PS5GreenApple/actions/workflows/ci.yml/badge.svg)](https://github.com/Blackbatman/PS5GreenApple/actions/workflows/ci.yml)
![License](https://img.shields.io/badge/license-GPL--3.0-blue)
![Platform](https://img.shields.io/badge/platform-PS5%20%7C%20macOS%20%7C%20Windows%20%7C%20Linux-lightgrey)

</div>

## What is this?

PS5GreenApple turns your jailbroken PS5 into a (fake) Mac. It is a native
payload `.elf` — not a web exploit page — that draws a complete macOS Sonoma–
inspired desktop on top of a game console: boot chime animation included
(minus the chime), translucent menu bar, glass dock, real apps, and a
Boot Camp app that pokes fun at the fact that you are *not* on a Mac.

Everything is rendered by a hand-written software rasterizer into a single
1920×1080 ARGB8888 framebuffer — no GPU, no shaders, no PSSL. Text is drawn
with stb_truetype over Liberation fonts embedded directly in the binary, so
the payload has zero external asset dependencies.

## How it runs

```
              ┌──────────────────────────────────────────────────┐
 PS5 (jailbroken)  exploit chain → payload loader (TCP :9021)      │
              └───────────────────────┬──────────────────────────┘
                                      ▼
        ps5greenapple.elf  (ps5-payload-sdk + SDL2, userland only)
                                      ▼
        software rasterizer 1920×1080 ARGB8888 → macOS-style desktop
```

No kernel access, no registers, no partitions — the loader gives the ELF
a process and a framebuffer, and everything past that line is ours.

## Status

| | Status | Notes |
|---|---|---|
| 🖥️ Display | ✅ | 1920×1080, hand-written software rasterizer. No GPU acceleration — by design (userland) |
| 🎮 DualSense | ✅ | D-pad/stick focus cursor, touchpad pointer with tap-to-click, IME/OSK text input |
| 🪟 Window manager | ✅ | macOS-chrome windows, dock with running indicators, menu bar with live clock, power dialog |
| 📁 Apps | ✅ | Finder (real filesystem), Terminal (popen + builtins), TextEdit, About/System Report, Settings, Boot Camp, NEXUS, Credits |
| 💾 Persistence | ✅ | Settings + notes in `/data/PS5GreenApple/` |
| 🔊 Audio | ❌ | Not attempted — a userland mixer would be its own project |
| ⚙️ GPU acceleration | ❌ | The RDNA1 GPU sits untouched; we draw pixels on the CPU |
| 🧠 Real kernel | ❌ | This is a simulation. For the real thing, see below |

## What about *real* macOS on the PS5?

That exists too — but it is a different sport. [**rodri0x/ps5-hackintosh**](https://github.com/rodri0x/ps5-hackintosh)
boots actual **macOS Monterey (XNU 21.6.0) bare metal** on a fat PS5 via
Linux → crash-kexec → EDK2 UefiPayload → OpenCore, with measured kernel
patches (APIC IER, TSC 1596.3 MHz, Zen 2 cache topology). This project is
the *sibling* approach: same console, zero kernel access, ships as one ELF
you can `nc` into port 9021.

Their published hardware research (Oberon APU, Cyan Skillfish GPU, Salina
GbE NIC, NXP IW620 wireless) is exactly what our **System Report** and
**`fastfetch`** present — measured facts about the machine you are sitting
in front of, shown by a payload that never touches any of it.

The **NEXUS hub** (dock → NEXUS, `L1/R1` pages) now carries a **Boot
Manager**: an honest chain-load catalog — macOS bare-metal route, Windows
7/10/11, CachyOS, Ubuntu, Arch, Fedora, Nobara, Mint, Omarchy — color-coded
by what is actually possible on a PS5 today (red = not bootable, green =
runs via a documented chain, amber = community rebuild). On the desktop
ports the same page **really launches QEMU VMs** from your ISOs. Full
analysis: [`docs/BOOT-MANAGER.md`](docs/BOOT-MANAGER.md). Every repo we
build on or learned from is credited in-app (dock → **Credits**) and in
[`CREDITS.md`](CREDITS.md).

## Ports

| Port | Status |
|---|---|
| Jailbroken PS5 (FW 3.00–13.60) | ✅ `ps5greenapple.elf` — the shipped payload |
| macOS arm64 | ✅ `make sim` (+ CI binary) |
| macOS Intel | ✅ `make sim` (+ CI binary) |
| macOS universal | ✅ CI `lipo` build |
| Windows x64 / x86 | ✅ `make windows` / `make windows-x86` (+ SDL2.dll) |
| Linux x86_64 / arm64 | ✅ `make sim` / `make host` (+ CI binaries) |

Build guides per platform: [`docs/PORTS.md`](docs/PORTS.md).

## Features

| Area | Details |
|------|---------|
| **Boot** | Fading Apple-logo boot animation with progress bar and a ktty-style verbose log — our own true init lines, in homage to bare-metal bring-up (`X` skips) |
| **Desktop** | Sonoma dark theme, 3 procedural aurora wallpapers, translucent menu bar with live clock, glass dock with running-app indicators and tooltips |
| **Navigation** | D-pad focus cursor with animated selection ring (PS5-style), full DualSense mapping, on-screen keyboard |
| **Finder** | Real filesystem browser — browse `/data`, `/mnt/usb0`, `/`, open folders, launch `.txt` files in TextEdit |
| **Terminal** | Real shell via `popen()` **plus offline builtins**: `fastfetch` (system summary with ASCII apple), `help`, `uptime`, `clear`, `hackintosh` — builtins work even in `NO_SHELL` builds |
| **TextEdit** | OSK-driven text editor, saves to `/data/PS5GreenApple/notes.txt` |
| **About** | "About This Mac" page + full System Report (SoC, CPU, memory, bandwidth, GPU, NIC, wireless, USB, kernel, firmware, loader) — live `sysctl` facts + documented Oberon platform data |
| **Cluster Telemetry** | Live dashboard in About This Mac: rolling unified-VRAM pool and an 8-core thread-load matrix rendered from a sandbox-local mock buffer |
| **Settings** | Wallpaper, accent color, clock format, FPS overlay — persisted to `/data/PS5GreenApple/settings.ini` |
| **NEXUS** | OS selection hub: **Windows 7 / 8.1 / 10 / 11 version picker**, macOS, and an 8-flavor Linux roster (Ubuntu, Fedora, Arch, Debian, CachyOS, Nobara, **Mint, Omarchy**) with animated icons, instant desktop re-theme, and honest per-OS status lines — it says on-screen that no OS boots from the hub. Full matrix: [docs/OS_SUPPORT.md](docs/OS_SUPPORT.md) |
| **Boot Camp** | Detects Linux `bzImage`/initramfs payloads and NTFS/exFAT Windows volumes; opens preview shells with **Windows** and **Linux** window chrome; the whole desktop background instantly re-styles to the selected OS theme — macOS **Aqua Slate**, Windows **Fluent Core**, Linux **Wayland Matrix** — in a single frame. Foreign shells are fully interactive: the Windows taskbar runs an expanded two-column cascading **Start menu** (pinned app dispatch with shortcut hints, a Recent Workspaces panel whose entries open read-only workspace snapshots in TextEdit, and sandboxed shutdown) with pointer-hover highlights on every shell control, Linux boots through an animated **Plymouth-style splash** (wordmark follows the NEXUS roster pick) into a GNOME desktop with its own app drawer, and DualSense-touchpad / host-mouse clicks route by coordinates |

### DualSense controls

| Button | Action |
|--------|--------|
| D-pad / left stick | Move focus between hotspots |
| ✕ Cross | Activate selected item |
| ○ Circle | Back / close window |
| □ Square | Save in TextEdit |
| R1 / L1 (or R2 / L2) | Scroll focused window |
| OPTIONS | Power dialog (restart) |
| PS button | (Reserved) |

## Hardware reference (shown in System Report / fastfetch)

| Part | Value | Source |
|---|---|---|
| SoC | AMD **Oberon** APU — Zen 2, 8 cores / 16 threads | public documentation + ps5-hackintosh measurements |
| Memory | 16 GB GDDR6 unified, 448 GB/s | public documentation |
| GPU | RDNA1 **Cyan Skillfish** (PCI `1002:13fc`) | ps5-hackintosh research |
| Ethernet | Sony **Salina** GbE (PCI `104d:9104`) | ps5-hackintosh research |
| Wireless | NXP **IW620** Wi-Fi/BT combo | ps5-hackintosh research |
| USB | AMD xHCI (`1022:13ed`) + Sony xHCI | ps5-hackintosh research |

## Known limitations

- **Software rendering only.** Every pixel is rasterized on the CPU. There is no GPU path and none is planned — staying inside the loader sandbox is the point of the project.
- **No audio.** The payload never opens an audio device.
- **`popen()` availability**: builds made with `-DNO_SHELL` fall back to builtins only (`fastfetch` still works).
- **Settings scope**: what persists is what Settings/TextEdit write under `/data/PS5GreenApple/`. Nothing else is saved.
- **It is a simulation**: the telemetry dashboard's numbers are sandbox-local mock data, labeled as such in the UI.

## Screenshots

| Boot + verbose log | Finder | fastfetch |
|------|--------|----------|
| ![boot](screenshots/01b-boot-verbose.png) | ![finder](screenshots/04-finder.png) | ![fastfetch](screenshots/08b-terminal-fastfetch.png) |

| On-screen keyboard | Boot Camp | NEXUS |
|--------------------|-----------|---------------|
| ![osk](screenshots/07-terminal-osk.png) | ![bootcamp](screenshots/11-bootcamp.png) | ![nexus](screenshots/14b-nexus.png) |

| NEXUS Windows picker | NEXUS Linux roster | Persona handoff (Omarchy splash) |
|----------------------|---------------------|----------------------------------|
| ![win-picker](screenshots/14c-nexus-windows.png) | ![linux-roster](screenshots/14d-nexus-linux.png) | ![persona](screenshots/14e-linux-persona.png) |

| NEXUS Boot Manager | Boot Manager detail | Credits app |
|--------------------|---------------------|----------|
| ![bootmgr](screenshots/14f-nexus-bootmgr.png) | ![detail](screenshots/14g-nexus-bootmgr-detail.png) | ![credits](screenshots/14i-credits.png) |

| Boot intent STAGED (v2.1) | Honest SIMULATED state (v2.1) | Boot Camp real volumes (v2.1) |
|---------------------------|-------------------------------|-------------------------------|
| ![staged](screenshots/nexus-stage-ok.png) | ![simulated](screenshots/nexus-stage-simulated.png) | ![volumes](screenshots/bootcamp-volumes.png) |

All screenshots are real output: `make shots` runs the app headless and
captures them from the actual framebuffer (see `scripts/demo-script.txt`).

## Building

### 1. Toolchain

Install [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk) and export it:

```bash
git clone https://github.com/ps5-payload-dev/sdk
export PS5_PAYLOAD_SDK=$(pwd)/sdk
export PATH=$PATH:$PS5_PAYLOAD_SDK/bin
```

### 2. SDL2 for PS5

The UI uses SDL2 for video + DualSense input. Build the PS5 SDL port once
and install it into the SDK:

```bash
git clone --recursive https://github.com/ps5-payload-dev/SDL
cd SDL && mkdir build && cd build
../configure --host=x86_64-pc-freebsd12-elf \
    --prefix=$PS5_PAYLOAD_SDK/target \
    --disable-shared --enable-static
make -j$(nproc) && make install
```

### 3. Build the payload

```bash
make            # -> ps5greenapple.elf
make deploy     # same, then sends it to $PS5_HOST:$PS5_PORT (9021)
```

### Host-side testing (no PS5 needed)

The exact same UI code runs headless on any Linux/macOS box and writes PNG
screenshots driven by a script — that is how the images in this README were
produced:

```bash
make host       # -> build/host/ps5greenapple-dump
make shots      # renders scripts/demo-script.txt into shots/*.png (21 shots)
```

### Windows (x64 and x86, mingw-w64)

The headless desktop builds as a static Windows executable (Terminal runs
its builtins; the `cmd.exe` passthrough is compiled out with `NO_SHELL`):

```bash
# Debian/Ubuntu: sudo apt install gcc-mingw-w64-x86-64 gcc-mingw-w64-i686
# macOS:         brew install mingw-w64
make win-x64    # -> build/x64/ps5greenapple-dump.exe (PE32+)
make win-x86    # -> build/x86/ps5greenapple-dump.exe (PE32)
```

Run it the same way as the host dump:
`build\x64\ps5greenapple-dump.exe --script scripts/demo-script.txt --outdir shots`
(from a PowerShell/cmd prompt — no MSYS needed for the binary itself).
The SDL2 *windowed* sim stays macOS/Linux-only; the PS5 payload is built with
the ps5-payload-sdk toolchain, not mingw.

CI (`.github/workflows/ci.yml`) builds both the host screenshots and the
PS5 ELF on every push; the ELF is attached as a workflow artifact.

## Installing on the PS5

Full walkthrough in **[docs/INSTALL.md](docs/INSTALL.md)**. Short version —
pick the loader you already use:

### etaHEN + elfldr (recommended)
1. Jailbreak with your exploit chain for your firmware (e.g. **Relapse / UMTX**
   for 13.60+, BD-J or WebKit for lower FW) and run **etaHEN**.
2. Start the **ELF loader** from etaHEN's toolbox (or run
   [ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr)).
3. From your PC:
   ```bash
   nc -q0 <PS5-IP> 9021 < ps5greenapple.elf
   ```

### ps5-payload-websrv (browser launch)
1. Send [websrv](https://github.com/ps5-payload-dev/websrv) to port `9021`.
2. Copy the release folder to your PS5 or USB stick:
   ```
   /data/homebrew/PS5GreenApple/eboot.elf        <- ps5greenapple.elf
   /data/homebrew/PS5GreenApple/sce_sys/icon0.png
   ```
   (`/mnt/usb0/homebrew/...` works too)
3. Open `http://<PS5-IP>:8080/` on any device and click the icon.

### WebKit Autoloader tile
See [`tile/`](tile/) — drop the folder on a USB stick under `PS5/WWW/tile/`
to launch straight from the WebKit Autoloader without a PC on the network.

## Project layout

```
├── src/                 # all C sources (single-window apps, software renderer)
│   ├── gfx.c            # ARGB8888 software rasterizer (clipping, AA, gradients)
│   ├── font.c fonts.S   # stb_truetype + .incbin'd Liberation fonts
│   ├── desktop.c wm.c   # shell: wallpaper, menubar, dock, dialogs, windows
│   ├── app_*.c          # Finder / Terminal / TextEdit / About / Settings / Boot Camp
│   ├── backend_sdl2.c   # PS5 + desktop SDL2 backend (DualSense, video out)
│   └── backend_dump.c   # headless scripted-screenshot backend
├── assets/fonts/        # Liberation Sans/Mono (SIL OFL 1.1)
├── scripts/             # demo script, packaging, smoke tests
├── tile/                # WebKit Autoloader tile
├── docs/                # INSTALL, ARCHITECTURE, OS_SUPPORT, PORTS, BOOT-MANAGER,
│                        # push guide, release notes
├── AGENTS.md            # AI-agent harness (feature_list.json + init.sh + progress log)
└── .github/workflows/   # CI + release: screenshots, PS5 ELF, Windows x64/x86 (dump + SDL
                         # sim), mac universal, linux arm64
```

## Local settings

`cp .env.example .env` — the same `.env` convention ps5-hackintosh uses.
`make deploy` reads `PS5_HOST` / `PS5_PORT` from it, and the send scripts
inside the homebrew package fall back to it when no IP is passed.

## Firmware support

The payload targets the ps5-payload-sdk ELF loader, which is available on
every jailbreakable firmware (3.00 – 13.60 at time of writing) through
etaHEN's built-in ELF loader or ps5-payload-dev/elfldr. The app itself does
not care which exploit landed the loader — if `nc` to port 9021 works, so
does PS5GreenApple.

> **Disclaimer**: this is a homebrew toy desktop, not an actual macOS port
> and not affiliated with Apple or Sony. Use at your own risk on your own
> console.

## Credits & inspiration

PS5GreenApple exists because of the PS5 scene and open source: the full
annotated list with licenses lives in **[CREDITS.md](CREDITS.md)** (all URLs
API-verified November 2026) — or just open the **Credits** app on the dock.
Every URL in the table below was also fetched and verified for the v2.0.0
release.

| Project | What this project takes from it | License |
|---|---|---|
| [ps5-payload-dev/sdk](https://github.com/ps5-payload-dev/sdk) | The payload toolchain and loader conventions this ELF is built on | GPL-3.0 |
| [ps5-payload-dev/elfldr](https://github.com/ps5-payload-dev/elfldr) | The port-9021 ELF loader the payload ships through | GPL-3.0 |
| [ps5-payload-dev/SDL](https://github.com/ps5-payload-dev/SDL) | SDL2 port the UI runs on (video + DualSense) | zlib |
| [libsdl-org/SDL](https://github.com/libsdl-org/SDL) | SDL2 itself | zlib |
| [rodri0x/ps5-hackintosh](https://github.com/rodri0x/ps5-hackintosh) | **The project's stated inspiration**: its fastfetch-style summary, ktty-style verbose boot aesthetic, honest hardware-facts reporting, and docs conventions (boot-chain diagram, status matrix, known-limitations) are homages to their approach. Their measured Oberon hardware facts (Cyan Skillfish, Salina GbE, NXP IW620) are what System Report displays | MIT |
| [ps5-linux/ps5-linux-loader](https://github.com/ps5-linux/ps5-linux-loader) | The real bare-metal Linux door on a PS5 — referenced (never claimed) by NEXUS and [docs/OS_SUPPORT.md](docs/OS_SUPPORT.md) | GPL-3.0 |
| [nothings/stb](https://github.com/nothings/stb) | stb_truetype + stb_image_write (vendored in `third_party/`) | Public domain / MIT |
| [liberationfonts/liberation-fonts](https://github.com/liberationfonts/liberation-fonts) | The embedded Liberation Sans/Mono faces | SIL OFL 1.1 |
| Linux Mint ([github.com/linuxmint](https://github.com/linuxmint)) and [Omarchy](https://github.com/omacom/omarchy) | NEXUS roster entries (theme personas) — credited as the distros they represent | per-component / MIT |
| [acidanthera/OpenCorePkg](https://github.com/acidanthera/OpenCorePkg) and [tianocore/edk2](https://github.com/tianocore/edk2) | Cited as the real macOS boot-chain components ps5-hackintosh uses — named so readers know where the actual bare-metal work happens | BSD-3-Clause / BSD-2-Clause-Patent |

Agent-assisted development on this repo follows the harness in
[AGENTS.md](AGENTS.md), adapted from Claude's
"Harnesses for Long-Running Agents" guide.

## License

GPL-3.0-or-later — see [LICENSE](LICENSE). Built on ps5-payload-sdk
(GPLv3+), which is why this project carries the GPL. Embedded components:
Liberation fonts (SIL OFL 1.1), stb_truetype/stb_image_write (public domain
/ MIT), SDL2 (zlib license). Their notices are preserved at the end of the
LICENSE file.
