# CREDITS & Inspirations

PS5GreenApple is a fan project standing on the shoulders of the PS5 homebrew
scene and the wider open-source world. Every repository below was **verified
against the GitHub API in November 2026** (owner, license, activity). If a
repo inspired a feature, it says so. Nothing here is affiliated with, endorsed
by, or derived from Sony, Apple or Microsoft.

The same list ships **inside the app**: dock → **Credits** (and NEXUS →
`L1/R1` → *Quick Credits*).

---

## Foundation — this payload builds on it

| Repository | License | What we take from it |
| --- | --- | --- |
| [john-tornblom/ps5-payload-sdk](https://github.com/john-tornblom/ps5-payload-sdk) | GPL-3.0 | The SDK this whole project compiles against: dynamic linking, prospero toolchain wrappers, target libs. (Archived upstream 2024-04 — still the standard.) |
| [john-tornblom/ps5-payload-elfldr](https://github.com/john-tornblom/ps5-payload-elfldr) | GPL-3.0 | The ELF loader that puts payloads like ours on port 9021. (Archived upstream 2024-04.) |
| [ps5-payload-dev/SDL](https://github.com/ps5-payload-dev/SDL) | Zlib | SDL2 port that gives us video, DualSense pads and USB keyboards on the PS5. |
| [libsdl-org/SDL](https://github.com/libsdl-org/SDL) | Zlib | Simple DirectMedia Layer — the window/input core on every desktop port. |
| [nothings/stb](https://github.com/nothings/stb) | Public domain | `stb_truetype` renders every glyph you see; `stb_image_write` writes the PNG screenshots. |
| [Liberation Fonts](https://github.com/liberationfonts/liberation-fonts) | SIL OFL 1.1 | The TTFs embedded into the binary via `src/fonts.S`. |

## Jailbreak scene — the door in

| Repository | License | What we take from it |
| --- | --- | --- |
| [flatz/PS5-UMTX-Jailbreak](https://github.com/flatz/PS5-UMTX-Jailbreak) · [PS5Dev fork](https://github.com/PS5Dev/PS5-UMTX-Jailbreak) | Unlicense | The WebKit-based kernel exploit + jailbreak that makes userland payloads possible (FW 3.00–13.60 era). |
| [itsPLK/ps5-webkit-autoloader](https://github.com/itsPLK/ps5-webkit-autoloader) | GPL-3.0 | The USB tile autoloader — the no-PC load route we ship in our homebrew package. |
| [idlesauce/umtx2](https://github.com/idlesauce/umtx2) | Unlicense | UMTX2 exploit for early firmwares. |

## Inspiration — the NEXUS idea was born here

| Repository | License | What we take from it |
| --- | --- | --- |
| [rodri0x/ps5-hackintosh](https://github.com/rodri0x/ps5-hackintosh) | MIT | **The project this whole effort was aiming at.** Bare-metal macOS 12 (XNU 21.6.0) on the PS5's Zen 2 SoC via `ps5-linux-loader → Linux → crash-kexec → EDK2 UEFI payload → OpenCore → boot.efi`. Our NEXUS Boot Manager catalog, the `.env` convention, the verbose-boot (ktty-style) overlay and the Oberon hardware facts in System Report all come from its research and documentation. PS5GreenApple itself stays userland — the boot-level chain remains their work, fully credited. |
| [ps5-linux/ps5-linux-loader](https://github.com/ps5-linux/ps5-linux-loader) | GPL-3.0 | How Linux actually runs on a PS5 (HV exploit → custom bootloader). The "RUNS on PS5" rows in our Boot Manager point at this chain. |
| [ps5-linux/ps5-linux-image](https://github.com/ps5-linux/ps5-linux-image) | — | USB distro image builder (Ubuntu / Arch / CachyOS / Fedora flavors). |
| [kholia/OSX-KVM](https://github.com/kholia/OSX-KVM) | — | macOS on QEMU/KVM — the desktop-VM route the Boot Manager launches Apple OSes through. |
| [acidanthera/OpenCorePkg](https://github.com/acidanthera/OpenCorePkg) | BSD-3-Clause | The OpenCore bootloader used by the bare-metal chain; `macrecovery` inside is also how hackintosh installers fetch macOS recovery. |

## Distributions — featured in the NEXUS catalog

| Repository | License | Role |
| --- | --- | --- |
| [CachyOS/linux-cachyos](https://github.com/CachyOS/linux-cachyos) | GPL-3.0 | CachyOS kernel + distro (official ps5-linux-image flavor). |
| [Nobara-Project/nobara-images](https://github.com/Nobara-Project/nobara-images) | — | Nobara image builder (community rebuild on PS5). |
| [linuxmint/cinnamon](https://github.com/linuxmint/cinnamon) | GPL-2.0 | Linux Mint desktop (community rebuild on PS5). |
| [omacom/omarchy](https://github.com/omacom/omarchy) | MIT | Omarchy Arch-based distro (community rebuild on PS5). |

---

## Trademarks & non-affiliation

- "PlayStation", "PS5" are trademarks of Sony Interactive Entertainment LLC.
- "macOS", "Mac" are trademarks of Apple Inc.
- "Windows" is a trademark of Microsoft Corporation.
- Linux is the trademark of Linus Torvalds; the distros belong to their projects.

PS5GreenApple is an independent fan work licensed **GPL-3.0**. It never
touches bare-metal state, kernels, partitions or any of the trademarks above —
it is a desktop *simulation* that renders with SDL2 and its own software
rasterizer. See `LICENSE`, and `docs/BOOT-MANAGER.md` for what is and is not
possible on real hardware.
