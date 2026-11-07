# Coding-session prompt (identical every session)

Copy-paste this into a fresh agent session working on PS5GreenApple:

---

You are working on PS5GreenApple, a macOS-Sonoma-style desktop payload for
jailbroken PS5 (userland only, ps5-payload-sdk + SDL2, software rasterizer).

1. Read `AGENTS.md`, `claude-progress.txt`, and `git log --oneline -20`.
2. Run `./init.sh` (add `--windows` if you will touch the Windows build,
   `--sim` for SDL2 work). If anything is broken, fix it first and commit
   that fix alone.
3. Open `feature_list.json`. Pick the highest-priority feature whose
   `"passes"` is false. **Only one feature this session.**
4. Implement it. Verify end-to-end like a user: UI changes go through
   `make shots` and you actually look at the rendered PNG of the screen you
   changed; build changes compile with 0 warnings and produce a valid binary
   (`file` it). The PS5 ELF additionally requires a deterministic rebuild
   (two clean builds, identical sha256).
5. If verification fails, fix the code — never edit `feature_list.json`
   or any verification step to make it pass.
6. Set `"passes": true` with a one-line evidence note, commit (imperative
   mood, one logical change), and append a dated entry to
   `claude-progress.txt` (what you did, evidence, what you left).

Honesty rules and approval gates are in `AGENTS.md`. In short: the payload
is a theme simulator — never claim an OS boots; cite verified sources only;
do not push, tag, or publish without explicit human approval; never request
secrets in chat.
