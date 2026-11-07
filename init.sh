#!/usr/bin/env bash
# init.sh - environment check + build + smoke test (AGENTS.md session loop, step 2)
#
# Usage:
#   ./init.sh              host build + scripted smoke render (the default gate)
#   ./init.sh --shots      full 18-shot pipeline render
#   ./init.sh --sim        also build the SDL2 sim (needs SDL2 dev files)
#   ./init.sh --windows    also build the mingw-w64 Windows dump binaries
#   ./init.sh --json       also validate feature_list.json
#
# Exit code 0 = green. Anything broken must be fixed before new feature work.
set -u

cd "$(dirname "$0")"
FAIL=0
PASS=0
say()  { printf '  \033[32mPASS\033[0m  %s\n' "$1"; PASS=$((PASS+1)); }
bad()  { printf '  \033[31mFAIL\033[0m  %s\n' "$1"; FAIL=$((FAIL+1)); }
head_() { printf '\n== %s\n' "$1"; }

WANT_SIM=0; WANT_WIN=0; WANT_SHOTS=0; WANT_JSON=0
for a in "$@"; do
  case "$a" in
    --sim) WANT_SIM=1 ;; --windows) WANT_WIN=1 ;;
    --shots) WANT_SHOTS=1 ;; --json) WANT_JSON=1 ;;
    *) echo "unknown flag: $a"; exit 2 ;;
  esac
done

head_ "toolchain"
CC_BIN="${CC:-cc}"
command -v "$CC_BIN" >/dev/null 2>&1 && say "$CC_BIN: $( ($CC_BIN --version 2>/dev/null || $CC_BIN -V 2>/dev/null) | head -1)" \
  || { bad "no C compiler ($CC_BIN)"; }
command -v make >/dev/null 2>&1 && say "make: $(make --version | head -1)" || bad "no make"

head_ "host build (0 warnings expected)"
if make host > /tmp/init_host.log 2>&1; then
  if grep -qiE 'warning|error' /tmp/init_host.log; then
    bad "host build emitted diagnostics:"; grep -iE 'warning|error' /tmp/init_host.log | head -5
  else say "host dump built clean"; fi
else bad "make host failed"; tail -20 /tmp/init_host.log; fi

head_ "smoke render"
SMOKE_DIR=/tmp/psa_smoke
rm -rf "$SMOKE_DIR" && mkdir -p "$SMOKE_DIR"
printf 'wait 600\nshot _smoke_desktop\nexit\n' > "$SMOKE_DIR/smoke.txt"
if ./build/host/ps5greenapple-dump --script "$SMOKE_DIR/smoke.txt" --outdir "$SMOKE_DIR" \
     > "$SMOKE_DIR/run.log" 2>&1 && [ -f "$SMOKE_DIR/_smoke_desktop.png" ]; then
  SIZE=$(wc -c < "$SMOKE_DIR/_smoke_desktop.png")
  if [ "$SIZE" -gt 20000 ]; then say "smoke PNG rendered ($SIZE bytes)"
  else bad "smoke PNG suspiciously small ($SIZE bytes)"; fi
else bad "smoke render failed"; tail -10 "$SMOKE_DIR/run.log" 2>/dev/null; fi

if [ "$WANT_JSON" -eq 1 ]; then
  head_ "feature list"
  if command -v python3 >/dev/null 2>&1; then
    python3 - <<'EOF' && say "feature_list.json valid JSON" || bad "feature_list.json invalid"
import json,sys
d=json.load(open('feature_list.json'))
assert isinstance(d.get('features'),list) and len(d['features'])>0
sys.exit(0)
EOF
  else bad "python3 not available for JSON validation"; fi
fi

if [ "$WANT_SHOTS" -eq 1 ]; then
  head_ "screenshot pipeline"
  if make shots > /tmp/init_shots.log 2>&1; then
    N=$(ls shots/*.png 2>/dev/null | wc -l)
    [ "$N" -ge 21 ] && say "shots rendered: $N" || bad "expected >=21 shots, got $N"
  else bad "make shots failed"; tail -10 /tmp/init_shots.log; fi
fi

if [ "$WANT_SIM" -eq 1 ]; then
  head_ "SDL2 sim"
  if command -v sdl2-config >/dev/null 2>&1; then
    make sim > /tmp/init_sim.log 2>&1 && say "sim built clean" \
      || { bad "make sim failed"; tail -10 /tmp/init_sim.log; }
  else bad "sdl2-config not found (see docs/INSTALL.md distro table)"; fi
fi

if [ "$WANT_WIN" -eq 1 ]; then
  head_ "Windows cross builds (mingw-w64)"
  for t in win-x64 win-x86; do
    if make "$t" > "/tmp/init_$t.log" 2>&1; then
      say "$t built"; file "build/${t#win-}/ps5greenapple-dump.exe" 2>/dev/null | sed 's/^/        /'
    else bad "$t failed"; tail -15 "/tmp/init_$t.log"; fi
  done
fi

head_ "summary"
printf '  %d passed, %d failed\n' "$PASS" "$FAIL"
[ "$FAIL" -eq 0 ] || exit 1
printf '\nNext: pick the highest-priority feature with "passes": false in feature_list.json. Only one.\n'
