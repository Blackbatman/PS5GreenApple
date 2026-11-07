# OS support matrix — what NEXUS offers, and what is real

NEXUS is the OS Selection Hub inside PS5GreenApple. **It is a theme/persona
picker.** Picking an OS re-styles the desktop canvas (wallpaper, chrome,
shell mock-ups) in a single frame. Nothing boots, nothing outside the
payload's canvas is touched, and no entry below claims otherwise — the hub
itself says `THEME PERSONA PICKER - NO OS BOOTS FROM HERE`.

## The roster

| NEXUS entry | What you get in-payload | Real bare metal on PS5? |
|---|---|---|
| **macOS** | Sonoma-style desktop persona (this whole payload), Aqua Slate chrome | **macOS Monterey 12.7.6 (XNU 21.6.0)** — see [rodri0x/ps5-hackintosh](https://github.com/rodri0x/ps5-hackintosh) (claims a Linux → crash-kexec → EDK2 UefiPayload → OpenCore → boot.efi chain on a fat PS5, FW 13.42, real console required) |
| **Windows 7 / 8.1 / 10 / 11** | Fluent persona: taskbar + cascading Start menu + `cmd.exe`-style shell mock (version string follows the picker) | **No public path.** No Windows GPU driver exists for the RDNA1 *Cyan Skillfish* GPU, no ACPI platform support, no Windows UEFI bring-up. Any claim otherwise would be fake — so NEXUS labels this entry *theme only, no driver stack* |
| **Linux — Ubuntu, Fedora, Arch, Debian, CachyOS, Nobara, Mint, Omarchy** | Persona canvas: GNOME-family flavors land on the shell renderer, the rest enter through a Plymouth-style splash wordmarked with the chosen distro | **Real Linux:** the [ps5-linux](https://github.com/ps5-linux) org's [ps5-linux-loader](https://github.com/ps5-linux/ps5-linux-loader) boots a custom Linux kernel on PS5 (Phat/Slim/Pro, FW 3.00–13.60). That is the door ps5-hackintosh also walks through |

## Why Windows is honest "no" (for now)

A native OS needs three things this project deliberately does not provide,
and that no public project provides for Windows on the PS5:

1. **GPU driver.** The PS5 GPU is RDNA1-class "Cyan Skillfish" (PCI
   `1002:13fc`). Linux has out-of-tree amdgpu bring-up work via the
   ps5-linux effort; macOS got register-level patches from ps5-hackintosh.
   Windows has neither a WDDM driver nor a community path to one.
2. **Platform bring-up.** ACPI tables, APIC/TSC fixes and IOMMU handling
   had to be hand-built for macOS (fake I/O APIC, patched MADT, TSC
   1596.3 MHz). Nothing equivalent exists for the Windows boot path.
3. **Boot chain.** The macOS chain needs Linux+kexec as a trampoline
   (one crash-kexec per jailbreak boot). Reusing it for `bootmgfw.efi` is
   conceivable in principle and implemented by no one — we will not
   pretend otherwise in the UI.

## Where the real thing lives

- **macOS bare metal:** <https://github.com/rodri0x/ps5-hackintosh> (MIT).
  Their README documents the full chain, hardware facts, and limitations
  (one display mode, no shutdown, USB-boot only, internal SSD blocked).
- **Linux bare metal:** <https://github.com/ps5-linux/ps5-linux-loader>
  (GPL-3.0) — HV-exploit Linux loader; the ps5-linux org tracks distro
  bring-up from there.
- **Payload loader (port 9021)** this project ships on:
  <https://github.com/ps5-payload-dev/elfldr> (GPL-3.0), part of
  [ps5-payload-dev/sdk](https://github.com/ps5-payload-dev/sdk) (GPL-3.0).

## Persona → renderer mapping (for contributors)

`src/desktop.c` carries the roster bridge:

- `desktop_set_linux_persona(hub)` — hub flavors 0–7 (Ubuntu, Fedora, Arch,
  Debian, CachyOS, Nobara, Mint, Omarchy). GNOME-family flavors
  (Ubuntu, Fedora, Nobara, Mint) open the shell renderer; the rest enter via
  the Plymouth-style splash, whose wordmark is the lowercased persona name.
- `desktop_set_windows_version(v)` — 0=7, 1=8.1, 2=10, 3=11. Currently
  drives the Boot Camp shell mock's `ver` line and the NEXUS toast.

Boot Camp mirrors the same honesty: it detects real Linux boot files
(`bzImage`/`initramfs`) and NTFS/exFAT volumes, and its footer states the
persona boundary plus the real-boot projects.
