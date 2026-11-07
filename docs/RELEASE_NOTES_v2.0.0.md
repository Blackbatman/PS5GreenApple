# Release notes — v2.0.0 "multi-platform & honest roster edition"

Tag: `v2.0.0` — push instructions in [docs/PUSH_GUIDE.md](PUSH_GUIDE.md).
Every claim below was verified in-session; see `claude-progress.txt` and
`feature_list.json` (all `passes: true` with evidence) for the receipts.

## New

- **NEXUS honest OS roster.** The hub now says on-screen
  `THEME PERSONA PICKER - NO OS BOOTS FROM HERE` and shows an honest status
  line under every selection. Windows gains a **7 / 8.1 / 10 / 11 version
  picker**; the Linux roster grows to **8 flavors** — Ubuntu, Fedora, Arch,
  Debian, CachyOS, Nobara, **Mint** (Key Lime), **Omarchy** (Black Sesame).
  Status lines credit the real-boot projects instead of implying
  bootability: macOS → rodri0x/ps5-hackintosh, Linux → ps5-linux-loader,
  Windows → *theme only, no driver stack*.
- **Persona handoff.** Hub selection lands in the shell: GNOME-family
  distros open the shell renderer, splash-family distros enter through the
  Plymouth-style splash whose wordmark now follows the pick
  (`omarchy` rendered and verified). The Boot Camp `cmd.exe` mock reflects
  the chosen Windows version's build string.
- **Windows port (x64 + x86).** `make win-x64` / `make win-x86` produce
  static PE binaries via mingw-w64 (0 warnings both arches; imports only
  KERNEL32 + msvcrt). Includes `_WIN32` shims, a Win32 sysinfo branch, a
  PE/COFF branch in `fonts.S`, a QPC clock in the dump backend, and Windows
  favorites in Finder. Runtime smoke on real Windows is the one item still
  pending (the build sandbox has no wine) — recorded in
  `feature_list.json`.
- **Agent harness.** `AGENTS.md` + `feature_list.json` + `init.sh` +
  `claude-progress.txt` + `docs/AGENT_SESSION_PROMPT.md` implement the
  long-running-agent pattern: one verified feature per session, `passes`
  flags with evidence, smoke gate before any work. `./init.sh` runs the
  build + render + Windows gates.
- **Credits & honest docs.** README gained a Credits & Inspiration table
  (10 rows; every URL fetched and verified this release), and
  `docs/OS_SUPPORT.md` documents what NEXUS offers vs. what is real,
  including *why* Windows-on-PS5 has no public path (GPU/ACPI/boot chain).
- **Homebrew package generator.** `scripts/make_homebrew_package.sh` is
  committed this time; it assembles the `/data/homebrew` layout, WebKit
  tile, `.env`-aware senders (bash + PowerShell), `param.json`,
  `SHA256SUMS.txt`, and verifies the zip round-trip before declaring OK.

## Fixed

- Demo pipeline grew to **21 shots** (NEXUS Windows picker, Linux roster,
  Omarchy persona handoff). Along the way: the dump backend's
  **128-command script cap silently truncated the demo script** once the
  new sections landed — cap raised to 256; the persona-restore leg now
  routes splash → Boot Manager → Boot Camp so the shutdown fade again
  captures the macOS desktop.

## Payload

- `ps5greenapple.elf` v2.0.0 — sha256 `d5361a11f7c6c1b5d34717943e714f2de61ea25b5509030b95ec7d5800770e8a`,
  built with ps5-payload-sdk 0.44 + LLVM 18.1.8 + ps5-payload-dev/SDL
  (official CMake path). **Deterministic: two clean builds, identical
  hash.** 0 warnings. CI will publish its own build of the same tag.

## Compatibility

- PS5: FW 3.00–13.60 via ps5-payload-dev/elfldr / etaHEN loader (unchanged).
- Host sim: macOS (arm64/Intel) and Linux unchanged (`make sim`).
- Linux distro notes updated for the 2024-2025 `sdl2-compat` packaging
  changes (Fedora 42+/Nobara, Arch/CachyOS/Omarchy) — docs/INSTALL.md.
- Windows: new (`make win-x64` / `win-x86`, static, NO_SHELL builtins).

## Known limitations (unchanged in spirit)

- Software rendering only; no audio; the payload never touches kernel,
  GPU, or partitions. NEXUS personas never claim to boot.
- Windows `.exe` runtime smoke pending a real Windows run (or wine).
