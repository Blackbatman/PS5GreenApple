# Release notes — v2.1.0 "greapple-v2" (real boot intent edition)

Tag: `v2.1.0`. This release replaces the fake NEXUS re-theming with the
**real boot-intent contract** defined in the NEXUS-OS project: the hub now
**writes `/data/NEXUS/boot-select.json`** for the NEXUS Linux stage to
consume, and Boot Camp lists **real volumes on this machine** via `lsblk`.
Nothing pretends to boot — the honest-status discipline of v2.0.x carries
over, now backed by a real, testable write path.

## The boot-intent contract (SM-01)

- **`src/nexus_boot.c` / `src/nexus_boot.h`** — new shared module: atomic
  boot-intent write (tmp file + `fsync` + `rename`), crash-recovery on the
  next stage (a leftover tmp file never becomes a half-written intent),
  `NEXUS_DATA_DIR` host override (the PS5 uses `/data`, desktop ports and
  tests use a local dir), and a typed error path when the data dir is not
  writable.
- The NEXUS hub, Boot Camp, Settings and Terminal pages all read/write the
  same intent. The status bar shows the live contract line:
  `BOOT INTENT // target=linux flavor=omarchy age=0s`.
- Consumers: the NEXUS-OS Linux stage (`nexus-boot-select.sh`) reads
  `boot-select.json` and kexecs the matching chain — verified end-to-end
  with a dry-run in the NEXUS-OS harness.

## Boot Camp: real volumes, honest policy

- `src/app_bootcamp.c` lists **real volumes on this machine** (`lsblk` on
  the Linux stage: name, fstype, size, label, `\x20` escape decoding),
  with mount/unmount actions and internal-NVMe entries flagged and
  **LOCKED BY POLICY** (upstream blocks the internal SSD on purpose).
- The page footer states exactly what STAGE does and does not do:
  STAGE writes `boot-select.json`; the Linux stage kexecs; nothing boots
  from the Boot Camp page itself.

## Honest staging states (and a real fail-safe)

- **STAGED** (`nexus-stage-ok.png`): preset kernel found on the boot USB
  → intent written, `chain L · READY`.
- **SIMULATED** (`nexus-stage-simulated.png`): flavor selected but no
  preset staged → the UI says so, in plain words, no fake progress.
- **FAIL** (`nexus-stage-fail.png`): the data dir is unwritable → the
  error is surfaced (`fail-setup-hub-open.png` shows the hub opening in
  the degraded state). On the host this is produced with a regular FILE
  used as the data dir (`make blocked-fixture`); on the PS5 it is the
  honest fail-safe if `/data` is not mounted.

## Tests

- `make nexus-unit` — **37/37 PASS** (`tests/test_nexus_boot.c`): atomic
  rename semantics, crash recovery, unwritable-dir error, SM-01 contract
  edges, `lsblk` parsing (fstype+size, no label, `\x20` escapes, internal
  NVMe flag, blank lines).
- `make host` — zero warnings (gcc -Wall -Wextra).
- `make shots` — the pipeline is now **30 captures** (was 25): the five
  v2.0.1 NEXUS pages, the three stage states, `bootcamp-volumes.png` and
  `fail-setup-hub-open.png`. The persona-splash visit was dropped from the
  demo script; the persona screens themselves are unchanged in the app
  (`14e-linux-persona.png` stays in the gallery).
- Patch applies cleanly to upstream `10b98b3` (v2.0.1); no source file
  outside the listed set is touched.

## Files changed (16)

`.gitignore`, `Makefile` (`nexus-unit`, `preset-fixture`, `blocked-fixture`
targets), `scripts/demo-script.txt`, **new** `scripts/demo-stage-fail.txt`,
`src/nexus_boot.c`, **new** `src/nexus_boot.h`, `src/app_bootcamp.c`,
`src/app_nexus.c`, `src/app_settings.c`, `src/app_terminal.c`,
`src/backend_dump.c`, `src/backend_sdl2.c`, `src/common.h`,
`src/settings.c`, `src/settings.h`, **new** `tests/test_nexus_boot.c`.

## Release assets (built and published automatically by CI)

Same per-port matrix as v2.0.1 (ELF, per-port dumps/sims, screenshots zip
now `ps5greenapple-screenshots-v2.1.0.zip` with 30 captures,
`SHA256SUMS.txt`). The PS5 ELF is built and published by CI from this tag.

## Known limitations (honest, unchanged)

- Nothing boots from this app: STAGE only writes the intent file, and the
  Linux stage does the kexec (see NEXUS-OS `bootchain/kexec/`).
- Software rendering only; no audio; the payload never touches kernel,
  GPU, or partitions.
- Real-hardware validation of the full chain (M/L/W) is tracked in the
  NEXUS-OS project as F18 — operator-gated, not part of CI.
