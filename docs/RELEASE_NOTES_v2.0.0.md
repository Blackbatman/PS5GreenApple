# Release notes — v2.0.0 "multi-platform & honest roster edition"

Tag: `v2.0.0` — push instructions in [docs/PUSH_GUIDE.md](PUSH_GUIDE.md).
Every claim below was verified in-session; see `claude-progress.txt` and
`feature_list.json` (all `passes: true` with evidence) for the receipts.

## Note on v1.1.0

A parallel implementation of the same brief was briefly published as
`v1.1.0`. The two histories diverged at v1.0.1 and could not be merged
safely, so **v2.0.0 supersedes it**: `main` now carries the v2.0.0 line,
while the `v1.1.0` tag and its release remain archived untouched. Two
lessons from that line are absorbed here: the release publish job waits for
*every* port artifact before snapshotting (the v1.1.0 publish initially
dropped the slower ports), and release assets are renamed per port so the
flat asset list stays unambiguous.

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

## Release assets (built and published automatically by CI)

Pushing the tag runs `release.yml`; the publish job starts only after all
four build jobs finish and attaches:

- `ps5greenapple.elf` — PS5 payload
- `ps5greenapple-dump-linux-x64` — Linux host renderer
- `ps5greenapple-sim-macos-arm64` — macOS SDL2 sim
- `ps5greenapple-dump-win-x64.exe` — Windows static renderer (`make win-x64`)
- `ps5greenapple-screenshots-v2.0.0.zip` — the 21-shot pipeline output
- `SHA256SUMS.txt` — checksums for everything above

The Homebrew package zip is attached manually per
[docs/PUSH_GUIDE.md](PUSH_GUIDE.md) §3.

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
