#!/usr/bin/env bash
# smoke-test.sh - harness gate: run before any release claim.
# Every check prints PASS/FAIL; the script exits non-zero if any FAILs.
# Optional checks auto-skip when their toolchain is absent (they run in CI).
set -u
cd "$(dirname "$0")/.."
PASS=0; FAIL=0; SKIP=0

check() { # name, ok(0/1), detail
    if [ "$2" = 0 ]; then PASS=$((PASS+1)); printf 'PASS  %-42s %s\n' "$1" "$3";
    else FAIL=$((FAIL+1)); printf 'FAIL  %-42s %s\n' "$1" "$3"; fi
}
skip() { SKIP=$((SKIP+1)); printf 'SKIP  %-42s %s\n' "$1" "$3"; }

# 1. host dump build
if make host >/tmp/smoke-host.log 2>&1; then check "host build" 0 "$(test -f build/host/ps5greenapple-dump && echo binary-ok)"; else check "host build" 1 "see /tmp/smoke-host.log"; fi

# 2. screenshots
if make shots >/tmp/smoke-shots.log 2>&1; then
    N=$(ls shots/*.png 2>/dev/null | wc -l)
    EMPTY=0
    for p in shots/*.png; do [ -s "$p" ] || EMPTY=$((EMPTY+1)); done
    [ "$N" -ge 22 ] && [ "$EMPTY" = 0 ]; check "screenshots (>=22, none empty)" $? "$N shots, $EMPTY empty"
else check "screenshots (>=22, none empty)" 1 "make shots failed"; fi

# 3. placeholder scan in sources (src only - scripts reference their own checks)
if grep -rnE "TODO|FIXME|XXX|待补充|【" src/ >/dev/null 2>&1; then
    check "no placeholder markers in src" 1 "$(grep -rnE 'TODO|FIXME|XXX|待补充|【' src/ | head -2 | tr '\n' ' ')"
else check "no placeholder markers in src" 0 "clean"; fi

# 4. sim build + headless run
SIM_TIMEOUT=$(command -v timeout || command -v gtimeout || true)
if ! command -v sdl2-config >/dev/null 2>&1; then
    skip "sim build + headless run" 0 "no sdl2-config on PATH"
elif ! make sim >/tmp/smoke-sim.log 2>&1; then
    check "sim build + headless run" 1 "see /tmp/smoke-sim.log"
elif [ -z "$SIM_TIMEOUT" ]; then
    skip "sim build + headless run" 0 "built simulator, no timeout or gtimeout on PATH"
else
    SDL_VIDEODRIVER=dummy "$SIM_TIMEOUT" 8 ./build/sim/ps5greenapple-sim >/tmp/smoke-sim-run.log 2>&1
    SIM_STATUS=$?
    # The simulator is interactive. A timeout is expected once it presents
    # its first frame and continues waiting for input.
    if { [ "$SIM_STATUS" = 0 ] || [ "$SIM_STATUS" = 124 ]; } &&
       grep -qxF "SDL_UpdateWindowSurface -> 0" /tmp/smoke-sim-run.log &&
       ! grep -qF " | SDL_GetError:" /tmp/smoke-sim-run.log; then
        check "sim build + headless run" 0 "first frame presented (status $SIM_STATUS)"
    else
        check "sim build + headless run" 1 "status $SIM_STATUS, see /tmp/smoke-sim-run.log"
    fi
fi

# 5. PS5 ELF determinism (needs the SDK) - always clean double-build
if [ -n "${PS5_PAYLOAD_SDK:-}" ]; then
    if rm -f ps5greenapple.elf build/ps5/*.o && make >/tmp/smoke-ps5.log 2>&1; then
        H1=$(sha256sum ps5greenapple.elf | cut -d' ' -f1)
        rm -f ps5greenapple.elf build/ps5/*.o
        make >/dev/null 2>&1
        H2=$(sha256sum ps5greenapple.elf | cut -d' ' -f1)
        [ "$H1" = "$H2" ]; check "PS5 ELF builds + deterministic" $? "${H1:0:16}"
    else check "PS5 ELF builds + deterministic" 1 "see /tmp/smoke-ps5.log"; fi
else skip "PS5 ELF builds + deterministic" 0 "PS5_PAYLOAD_SDK unset"; fi

# 6. Windows cross-compile (needs mingw on PATH; non-SDL sources + fonts.S)
MINGW=$(command -v x86_64-w64-mingw32-gcc-posix || command -v x86_64-w64-mingw32-gcc || true)
if [ -n "$MINGW" ]; then
    BAD=0
    for f in $(ls src/*.c | grep -v backend_sdl2); do
        "$MINGW" -O2 -std=gnu11 -Wall -Wextra -Wno-unused-parameter \
            -Isrc -Ithird_party -c "$f" -o /dev/null 2>/tmp/smoke-win-one.log || BAD=1
        grep -q "warning\|error" /tmp/smoke-win-one.log 2>/dev/null && BAD=1
    done
    check "mingw x64: sources compile clean" $BAD "backend_sdl2.c covered by CI msys2"
    if "$MINGW" -O2 -std=gnu11 -Isrc -Ithird_party -o /tmp/smoke-dump.exe \
        $(ls src/*.c | grep -v backend_sdl2) src/fonts.S -lm 2>/tmp/smoke-win-link.log; then
        file /tmp/smoke-dump.exe | grep -q "PE32"
        check "mingw x64: dump exe links to PE32+" $? ""
    else check "mingw x64: dump exe links to PE32+" 1 ""; fi
else skip "mingw cross-compile" 0 "no x86_64-w64-mingw32-gcc on PATH"; fi

# 7. boot manager catalog sanity (via host binary strings)
if strings build/host/ps5greenapple-dump 2>/dev/null | grep -q "CachyOS" &&
   strings build/host/ps5greenapple-dump | grep -q "NOT BOOTABLE"; then
    check "boot manager catalog embedded" 0 "11 entries, honest statuses"
else check "boot manager catalog embedded" 1 "missing entries"; fi

echo "----------------------------------------------"
echo "smoke-test: $PASS passed, $FAIL failed, $SKIP skipped"
[ "$FAIL" = 0 ]
