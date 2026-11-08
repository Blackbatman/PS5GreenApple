# Release notes — v2.0.1 "two lines, one tree" (merged edition)

Tag: `v2.0.1`. This release **merges the two parallel implementation lines**
that had diverged at v1.0.1: the offline v2.0.0 line (honest NEXUS roster,
Windows dump ports, root agent harness) and the v1.1.0 line published from a
parallel session (Boot Manager catalog with desktop QEMU launcher, Credits
app, per-port CI matrix). The merge commit unites both histories — pushing
`main` is now a plain fast-forward, no force needed.

Every claim below was verified in-session; see `claude-progress.txt` and
`feature_list.json` for the receipts. Gates: `init.sh` 7/7 PASS,
`scripts/smoke-test.sh` 7 PASS / 0 FAIL / 1 SKIP (sim covered by CI).

## What arrived from the v1.1.0 line

- **NEXUS Boot Manager page** (`src/bootmgr.c/h`, `docs/BOOT-MANAGER.md`):
  an honest chain-load catalog — 11 entries, color-coded by what is actually
  possible on a PS5 today (green = runs via a documented chain, red = NOT
  BOOTABLE, amber = community rebuild). On desktop ports it builds real
  QEMU command lines for your ISOs (`$HOME/PS5GreenApple/ISOs`); the PS5
  stays display-only, always.
- **Credits everywhere**: the **Credits app** on the dock
  (`src/app_credits.c`, licenses verified against the GitHub API) +
  `CREDITS.md` + a quick-credits page inside NEXUS.
- **Ports matrix**: macOS Intel + universal (`lipo`) sim, Linux arm64
  binaries, and SDL2-windowed Windows builds (`make windows` /
  `make windows-x86`, shipped as exe+SDL2.dll zips).
- **`scripts/smoke-test.sh`** — the release gate this release actually used.

## What survived from the v2.0.0 line

- The honest OS selector as NEXUS page 0 (`THEME PERSONA PICKER - NO OS
  BOOTS FROM HERE`), Windows 7/8.1/10/11 picker, 8-flavor Linux roster,
  persona handoff (GNOME shell vs Plymouth splash), Boot Camp cross-links.
- Static Windows dump builds `make win-x64` / `make win-x86` (PE32+/PE32,
  imports only KERNEL32 + msvcrt) — now built in CI and shipped as assets.
- Root agent harness (`AGENTS.md`, `feature_list.json`, `init.sh`,
  `claude-progress.txt`) — the v1.1.0 session log is distilled into ours;
  the duplicate `agent/` harness and the committed `dist/` binaries are
  dropped.

## Fixed during the merge

- **Circle no longer kills NEXUS on inner pages.** `desktop.c` closed the
  top window on every `O` press, so returning from the Boot Manager page
  closed the hub (latent in v1.1.0 as well). `nexus_handles_circle()` now
  tells the shell when a NEXUS page consumes the button.
- **Out-of-bounds read in the quick-credits page** when the window is
  taller than the list (row count clamped; latent in v1.1.0).
- Release publish job waits for **every** port artifact before snapshotting
  (the v1.1.0 publish race), and every asset is renamed per port — no
  collisions on the flat asset list.

## Payload

- `ps5greenapple.elf` v2.0.1 — sha256
  `9d3b2fc94d55ed680647c816b140a9afd429ba2500448bfc6b8789d7550a81cf`,
  built with ps5-payload-sdk 0.44 + LLVM 18.1.8 + ps5-payload-dev/SDL
  (official CMake path). **Deterministic: two clean builds, identical
  hash.** Full Sce stub import set; CI publishes its own build of the tag.

## Release assets (built and published automatically by CI)

- `ps5greenapple.elf` — PS5 payload
- `ps5greenapple-dump-linux-x64` / `-linux-arm64` — headless renderers
- `ps5greenapple-sim-macos-arm64` / `-macos-x64` / `-macos-universal` — SDL2 sims
- `ps5greenapple-sim-linux-arm64`
- `ps5greenapple-dump-win-x64.exe` / `-dump-win-x86.exe` — static, no DLL needed
- `ps5greenapple-sim-win-x64.zip` / `-win-x86.zip` — SDL2 sim + DLL
- `ps5greenapple-screenshots-v2.0.1.zip` — the 25-shot pipeline output
- `SHA256SUMS.txt` — checksums for everything above

The Homebrew package zip is attached manually per
[docs/PUSH_GUIDE.md](PUSH_GUIDE.md) §3.

## Known limitations (honest, unchanged)

- Software rendering only; no audio; the payload never touches kernel, GPU,
  or partitions. NEXUS personas never claim to boot; the Boot Manager page
  describes real chains instead (rodri0x/ps5-hackintosh, ps5-linux-loader).
- Real QEMU VM launch needs your ISO + qemu installed on the desktop port —
  catalog, ISO path and command preview are verified; an actual launch run
  is pending (needs a user-provided ISO).
- Windows `.exe` runtime smoke on real Windows still pending (no wine in
  the build sandbox).
