#!/usr/bin/env bash
# make_homebrew_package.sh - assemble the distributable homebrew package.
#
# Layout (the /data/homebrew convention websrv + loaders expect):
#   PS5GreenApple/
#     eboot.elf                 the payload
#     sce_sys/icon0.png         rendered by the project's own gfx/font stack
#     param.json                homebrew metadata
#     INSTALL.txt README.txt    human docs
#     send-linux-macos.sh       .env-aware nc sender
#     send-windows.ps1          .env-aware PowerShell sender
#     tile/PS5GreenApple/       WebKit Autoloader tile (index.html + payload.elf)
#     SHA256SUMS.txt
#
# Output: dist/PS5GreenApple-Homebrew-Package-v$VERSION.zip
# Verification: the script extracts the zip to a temp dir and runs
# sha256sum -c inside it before declaring success.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
VERSION="$(grep -oP '#define PSA_VERSION\s+"\K[0-9.]+' src/common.h)"
PKG="PS5GreenApple-Homebrew-Package-v$VERSION"
OUT="dist"
STAGE="$OUT/$PKG"

echo "==> Version: $VERSION"

# --- 1. build the ELF (SDK required) and the icon -------------------------
if [ -n "${PS5_PAYLOAD_SDK:-}" ] && [ -f "$PS5_PAYLOAD_SDK/toolchain/prospero.mk" ]; then
  echo "==> Building ps5greenapple.elf with $PS5_PAYLOAD_SDK"
  make clean > /dev/null 2>&1 || true
  make
elif [ ! -f ps5greenapple.elf ]; then
  echo "ERROR: PS5_PAYLOAD_SDK not set and no prebuilt ps5greenapple.elf present." >&2
  exit 1
else
  echo "==> Using existing ps5greenapple.elf"
fi

echo "==> Rendering sce_sys/icon0.png (make icon)"
make icon > /dev/null

# --- 2. stage the tree -----------------------------------------------------
rm -rf "$STAGE"
mkdir -p "$STAGE/PS5GreenApple/sce_sys" "$STAGE/PS5GreenApple/tile/PS5GreenApple"
cp ps5greenapple.elf "$STAGE/PS5GreenApple/eboot.elf"
cp build/icon0.png "$STAGE/PS5GreenApple/sce_sys/icon0.png"
cp build/icon0.png "$STAGE/PS5GreenApple/tile/PS5GreenApple/icon.png"
cp ps5greenapple.elf "$STAGE/PS5GreenApple/tile/PS5GreenApple/payload.elf"
cp tile/index.html "$STAGE/PS5GreenApple/tile/PS5GreenApple/index.html"
cp .env.example "$STAGE/PS5GreenApple/env.example"

cat > "$STAGE/PS5GreenApple/param.json" <<EOF
{
  "title": "PS5GreenApple",
  "version": "$VERSION",
  "author": "Blackbatman + agent contributors",
  "description": "macOS Sonoma-style desktop environment for jailbroken PS5 (userland payload)",
  "url": "https://github.com/Blackbatman/PS5GreenApple"
}
EOF

cat > "$STAGE/PS5GreenApple/send-linux-macos.sh" <<'EOF'
#!/usr/bin/env bash
# Send eboot.elf to the PS5 payload loader (port 9021).
# Usage: ./send-linux-macos.sh [PS5_IP]   (falls back to .env / env.example)
set -euo pipefail
CD="$(cd "$(dirname "$0")" && pwd)"
HOST="${1:-${PS5_HOST:-}}"
PORT="${PS5_PORT:-9021}"
if [ -z "$HOST" ] && [ -f "$CD/.env" ]; then HOST="$(grep -E '^PS5_HOST=' "$CD/.env" | cut -d= -f2)"; fi
if [ -z "$HOST" ] && [ -f "$CD/env.example" ]; then
  echo "No IP given. Copy env.example to .env, set PS5_HOST, re-run."
  exit 1
fi
command -v nc >/dev/null 2>&1 || { echo "nc (netcat) not found"; exit 1; }
echo "==> Sending eboot.elf to $HOST:$PORT ..."
nc -q0 "$HOST" "$PORT" < "$CD/eboot.elf"
echo "==> Done - the boot logo should appear on the TV."
EOF

cat > "$STAGE/PS5GreenApple/send-windows.ps1" <<'EOF'
# Send eboot.elf to the PS5 payload loader (port 9021) from Windows.
# Usage: .\send-windows.ps1 [-Host PS5_IP]   (falls back to .env)
param(
  [Parameter(Mandatory=$false)][string]$HostIp = "",
  [int]$Port = 9021
)
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $HostIp -and (Test-Path (Join-Path $here ".env"))) {
  $line = Get-Content (Join-Path $here ".env") | Where-Object { $_ -match "^PS5_HOST=" } | Select-Object -First 1
  if ($line) { $HostIp = $line -replace "^PS5_HOST=", "" }
}
if (-not $HostIp) { Write-Host "No IP given. Copy env.example to .env (PS5_HOST=...) and re-run."; exit 1 }
$elf = Join-Path $here "eboot.elf"
Write-Host "==> Sending eboot.elf to ${HostIp}:$Port ..."
$client = New-Object System.Net.Sockets.TcpClient($HostIp, $Port)
$stream = $client.GetStream()
$bytes = [System.IO.File]::ReadAllBytes($elf)
$stream.Write($bytes, 0, $bytes.Length)
$stream.Flush()
Start-Sleep -Milliseconds 500
$client.Close()
Write-Host "==> Done - the boot logo should appear on the TV."
EOF

cat > "$STAGE/PS5GreenApple/README.txt" <<EOF
PS5GreenApple v$VERSION - macOS Sonoma-style desktop for jailbroken PS5
========================================================================

Userland payload only: no kernel access, no partitions, no registers.
The NEXUS hub is a THEME picker - no OS boots from this payload.
Real bare-metal projects (see README on GitHub): rodri0x/ps5-hackintosh
(macOS Monterey) and ps5-linux/ps5-linux-loader (Linux).

Repo: https://github.com/Blackbatman/PS5GreenApple
License: GPL-3.0-or-later
EOF

cat > "$STAGE/PS5GreenApple/INSTALL.txt" <<EOF
Installing PS5GreenApple v$VERSION on a jailbroken PS5
=======================================================

WHAT THIS IS
  A native payload .elf (ps5-payload-sdk + SDL2) that draws a macOS
  Sonoma-style desktop. FW 3.00-13.60 via the standard payload loaders.

WHAT IT IS NOT
  - not a fake .pkg: FW 13.60-era payload-loader jailbreaks run raw ELF
    payloads; a signed fPKG needs infrastructure nobody should hand you
    in a zip. The /data/homebrew layout below IS the homebrew standard.
  - not an OS bootloader: NEXUS is a theme picker (honest roster in the
    hub UI and docs/OS_SUPPORT.md on GitHub).

THREE WAYS TO LAUNCH (pick one)
  1) etaHEN + elfldr (recommended)
     - jailbreak, start etaHEN, open its ELF loader (port 9021)
     - Windows: .\send-windows.ps1 <PS5-IP>
       Linux/macOS: ./send-linux-macos.sh <PS5-IP>
     - boot logo appears on the TV within seconds
  2) ps5-payload-dev/websrv (browser launch)
     - send websrv once, then FTP this folder's contents to
       /data/homebrew/PS5GreenApple/  (eboot.elf + sce_sys/icon0.png)
     - open http://<PS5-IP>:8080/ and click the icon
  3) WebKit Autoloader tile (no PC at launch time)
     - copy tile/PS5GreenApple/ (index.html + payload.elf + icon.png)
       to USB:  PS5\WWW\tile\PS5GreenApple\
     - open the Autoloader host page on the PS5 browser, pick the tile

VERIFY FIRST
  sha256sum -c SHA256SUMS.txt   (from inside this folder)

DATA
  Settings persist in /data/PS5GreenApple/ (settings.ini, notes.txt).
EOF

# --- 3. checksums + zip ----------------------------------------------------
echo "==> Writing SHA256SUMS.txt"
( cd "$STAGE/PS5GreenApple" && find . -type f ! -name SHA256SUMS.txt -printf '%P\n' | sort | xargs sha256sum > SHA256SUMS.txt )

echo "==> Zipping"
mkdir -p "$OUT"
rm -f "$OUT/$PKG.zip"
( cd "$OUT" && zip -q -r "$PKG.zip" "$PKG" )

# --- 4. verify the zip round-trips ----------------------------------------
echo "==> Verifying (extract + sha256sum -c)"
CHECKDIR="$(mktemp -d)"
unzip -q "$OUT/$PKG.zip" -d "$CHECKDIR"
( cd "$CHECKDIR/$PKG/PS5GreenApple" && sha256sum -c SHA256SUMS.txt --quiet )
rm -rf "$CHECKDIR"

echo "==> OK: $OUT/$PKG.zip ($(wc -c < "$OUT/$PKG.zip") bytes)"
