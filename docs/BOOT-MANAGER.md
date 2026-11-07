# NEXUS Boot Manager — what is real, what is not, and how

This document is the engineering truth behind the NEXUS hub's **Boot Manager**
page (`L1/R1` in NEXUS). It was written after a full study of
[`rodri0x/ps5-hackintosh`](https://github.com/rodri0x/ps5-hackintosh) (MIT,
active as of 2026-11), [`ps5-linux/ps5-linux-loader`](https://github.com/ps5-linux/ps5-linux-loader),
[`ps5-linux/ps5-linux-image`](https://github.com/ps5-linux/ps5-linux-image),
[`kholia/OSX-KVM`](https://github.com/kholia/OSX-KVM) and
[`acidanthera/OpenCorePkg`](https://github.com/acidanthera/OpenCorePkg) —
see `CREDITS.md` for the full list.

---

## 1. What PS5GreenApple is (and deliberately is not)

PS5GreenApple is an **unprivileged userland payload**: an SDL2 desktop
environment that the elfldr / WebKit-autoloader chain drops into a normal
process on a jailbroken PS5. It renders every pixel itself, keeps all state
in its own process, and never touches the kernel, devices, registers or
partitions. That is a hard design constraint of this project (see README).

**Consequence:** a userland process cannot boot another operating system.
Booting a different OS means owning the machine *before* the PS5 system
software does — that happens at the kernel/boot-chain level, one layer below
anything a payload process can reach. This is not a missing feature we chose
not to write; it is an architectural boundary shared by every userspace
homebrew on this platform.

## 2. What rodri0x/ps5-hackintosh actually does (the real chain)

The repo proves macOS 12.7.6 (XNU 21.6.0) can run **truly bare metal** on the
PS5's Zen 2 SoC — *"Not in a VM. Not streamed."* — but it does so with a
boot-level chain, not a userspace app:

```
WebKit jailbreak (FW 13.42 only)
  └─ send ps5-linux-loader.elf to port 9021  (netcat / send scripts)
      └─ rest mode → wake into Linux from USB   (crashkernel=400M, vram=20000000)
          └─ kexec_file_load(stage1, KEXEC_FILE_ON_CRASH)  + sysrq-c
              └─ stage 1 (identity map, AMD IOMMU off, hands Sony's real ACPI tables)
                  └─ EDK2 UefiPayload (framebuffer serial, TSC timer, PS5 DXE drivers)
                      └─ OpenCore (14 XNU kernel patches, fake IO-APIC MADT, iMac20,2)
                          └─ boot.efi → XNU → macOS desktop (16 threads, Ethernet kext)
```

Costs documented by the project: a **Mac is required** to build the macOS disk
and the EDK2 payload, a USB SSD, and **one boot attempt per jailbreak** (the
chain lives only until power loss). It targets firmware 13.42 only. Their own
QEMU/KVM phase was a development rehearsal lab; the shipped chain is bare metal.

**What we adopted (as userland-safe equivalents):**
- The **Boot Manager catalog** concept — presented honestly per OS (below).
- The **`.env` build convention** (`.env.example`, `Makefile` include).
- The **ktty-style verbose boot log** (our boot overlay is inspired by it).
- The **Oberon hardware facts** published by their research (displayed in
  System Report as strings; we never open a device).

**What we explicitly did NOT take:** any boot-chain code. That belongs to
their kernel-level project; PS5GreenApple stays userland by design.

## 3. Per-OS truth table (what the Boot Manager shows)

| OS | On a jailbroken PS5 | On desktop ports of PS5GreenApple |
| --- | --- | --- |
| **macOS 12 (bare metal)** | Possible **only** via the ps5-hackintosh chain above (FW 13.42, Mac + USB SSD, one boot per jailbreak) | Real local VM via QEMU/KVM (OSX-KVM route) — Boot Manager links the workflow instead of pretending to spawn a Mac VM from a config snippet |
| **Windows 11 / 10 / 7** | **Not possible today.** No AMD RDNA1 (Cyan Skillfish) or NVMe driver stack for Windows exists; the PS5 boot chain is closed. No project on Earth boots Windows on a PS5. | Real local VM from your ISO — the Boot Manager **actually launches** `qemu-system-x86_64` for you (UEFI for 10/11, legacy BIOS for 7) |
| **CachyOS / Ubuntu / Arch / Fedora** | **Runs** — official `ps5-linux-image` flavors; jailbreak → `ps5-linux-loader.elf` → port 9021 → rest mode → wake into USB image | Real local VM from your ISO (KVM/HVF/WHPX acceleration with TCG fallback) |
| **Nobara / Linux Mint / Omarchy** | Community rebuilds via the ps5-linux image builder — experimental, not official flavors | Real local VM from your ISO |

The PS5 column in the app is deliberately color-coded:
**red = not bootable**, **green = runs via a documented chain**, **amber =
community/experimental**. The payload itself never reboots or chain-loads
anything — pressing X on desktop ports opens the detail card whose
**LAUNCH VM** button spawns the VM **on your desktop machine**, inside a
window. On PS5 the button is display-only and says so.

## 4. How to actually run each OS on a PS5 (pointers, not cargo-cult steps)

- **Linux (CachyOS/Ubuntu/Arch/Fedora):** read the
  [ps5-linux-loader README](https://github.com/ps5-linux/ps5-linux-loader) and
  build your USB image with
  [ps5-linux-image](https://github.com/ps5-linux/ps5-linux-image). You send
  `ps5-linux-loader.elf` to port 9021 exactly like you send this payload.
- **macOS bare metal:** read the
  [ps5-hackintosh INSTALL/docs](https://github.com/rodri0x/ps5-hackintosh) —
  a Mac, a USB SSD and FW 13.42 are hard requirements.
- **Windows:** there is no PS5 path. Do not trust anyone selling one.
  On your PC, PS5GreenApple's Boot Manager launches it in QEMU for real.

## 5. Where the ports of PS5GreenApple run

| Port | Binary | Built by |
| --- | --- | --- |
| Jailbroken PS5 (FW 3.00–13.60) | `ps5greenapple.elf` (SDL2 + ps5-payload-sdk) | `make` with the SDK; CI `ps5-elf` job; homebrew package on the release |
| macOS arm64 | `ps5greenapple-sim` | `make sim`; CI `macos-sim` job |
| macOS Intel | `ps5greenapple-sim` | `make sim`; CI `macos-sim-intel` job |
| macOS universal | `ps5greenapple-sim-universal` | CI `macos-universal` job (lipo) |
| Windows x64 | `ps5greenapple.exe` (+ SDL2.dll) | `make windows`; CI msys2 MINGW64 job |
| Windows x86 | `ps5greenapple-x86.exe` (+ SDL2.dll) | `make windows-x86`; CI msys2 MINGW32 job |
| Linux x86_64 | `ps5greenapple-sim` / `-dump` | `make sim` / `make host`; CI linux jobs |
| Linux arm64 | `ps5greenapple-sim-arm64` / `-dump-arm64` | CI `linux-arm64` job; build from source on any distro (see PORTS.md) |
