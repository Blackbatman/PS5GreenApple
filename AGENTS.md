# AGENTS.md — how AI agents work on PS5GreenApple

This repo is maintained by a human with heavy AI-agent assistance across
sessions that share no memory. Everything here exists so that **a stranger
(or a fresh agent session) could pick the project up cold** and make one
piece of verified progress without breaking what already works.

The rules below merge two sources, both linked in the README credits:

1. **"Harnesses for Long-Running Agents"** — the initializer/coder pattern:
   one feature per session, `passes: false` until verified end-to-end,
   progress log + git history as the only memory.
2. **The AI-team operating rules** — real verification over fictional demo,
   narrow scope, approval before publishing, never request secrets in chat,
   stop if permissions or evidence are missing.

## The harness files

| File | Purpose |
|---|---|
| `feature_list.json` | Every feature, each with `"passes": true/false`. The project is "done" for a release only when every feature marked for that release is `true` — with evidence. |
| `claude-progress.txt` | Append-only session log. Each session reads it first, appends at the end. Git history is the other half of the memory. |
| `init.sh` | Environment check + build + smoke test. Run it first, every session. If anything is broken, fix that before new work. |
| `docs/AGENT_SESSION_PROMPT.md` | The identical prompt to give a fresh coding session. |

## Session loop (every coding session, no exceptions)

1. Read `claude-progress.txt` and `git log --oneline -20`.
2. Run `./init.sh` (add `--windows` / `--sim` for those toolchains when
   relevant). If anything is broken, fix it first.
3. Pick the **highest-priority feature in `feature_list.json` whose
   `"passes"` is false. Only one.**
4. Implement it. Verify it end-to-end like a user: for UI features that
   means rendered into the screenshot pipeline and actually looked at; for
   build features that means the target compiles clean and the binary is
   structurally valid. Never mark a test/verification pass without running it.
5. Set `"passes": true` (with a one-line evidence note), **never edit or
   delete a verification to make it pass** — flip the feature back to
   `false` and fix the code instead.
6. Commit (imperative mood, one logical change), then append to
   `claude-progress.txt`.

## Verification matrix ("done" means)

| Target | Command | Clean means |
|---|---|---|
| Host dump (Linux/macOS) | `make host` | 0 warnings |
| Screenshots | `make shots` | 21 PNGs, spot-check the changed ones visually |
| macOS/Linux sim | `make sim` (needs SDL2) | 0 warnings, binary runs |
| Windows x64 / x86 | `make win-x64` / `make win-x86` (mingw-w64) | 0 warnings, valid PE (check with `file`) |
| PS5 ELF | `make` with `PS5_PAYLOAD_SDK` set, or CI | 0 warnings, **build twice — identical sha256** (determinism) |

## Honesty rules (non-negotiable)

- The desktop is a **theme/persona simulator**. NEXUS and Boot Camp must
  never claim an OS actually boots. Real bare-metal work is credited to the
  projects that do it (see README → Credits).
- Every factual claim in docs (hardware names, package names, repo URLs)
  comes from a source that was actually opened. No invented URLs, versions,
  or benchmarks.
- Report failures as failures. A red CI job is information, not embarrassment.

## Approval gates

An agent must **stop and ask the human** before:

- pushing to GitHub, tagging a release, or publishing anything public;
- deleting branches, history, or files it did not create this session;
- changing CI workflows or release automation.

**Never request secrets in chat.** The user pushes with their own
credentials (see `docs/PUSH_GUIDE.md`). If an action is blocked by missing
permissions or missing evidence, stop and report — do not improvise.

## Code conventions

- C, `-std=gnu11`, must compile clean under `-Wall -Wextra -Wno-unused-parameter`.
- Zero external asset dependencies: art is drawn in code (`gfx_*`), fonts are
  the embedded Liberation set. **No emoji / non-ASCII glyphs in `font_draw`
  strings** — the embedded fonts are ASCII-safe.
- New host-portable code must keep the Windows dump build green
  (`common.h` carries the `_WIN32` shims; `fonts.S` carries Mach-O/ELF/PE
  branches).
- PS5 payloads stay userland-only: no kernel, no registers, no partitions.
