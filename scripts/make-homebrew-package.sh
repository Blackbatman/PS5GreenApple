#!/usr/bin/env bash
# make-homebrew-package.sh - build the PS5 homebrew package zip
#
# Output: dist/PS5GreenApple-v<VERSION>-Homebrew-Package.zip containing
#   PS5GreenApple/
#     eboot.elf                 the payload (built with the ps5-payload-sdk)
#     sce_sys/icon0.png         512x512 icon (rendered by tools/make_icon)
#     sce_sys/param.json        homebrew metadata
#     tile/PS5GreenApple/*      WebKit Autoloader USB tile (no-PC launch)
#     send-linux-macos.sh       nc-based sender
#     send-windows.ps1          PowerShell sender
#     INSTALL.txt               3-route install guide
#     SHA256SUMS.txt            self-verification manifest
#
# Requires: ps5-payload-sdk in the environment (make), zip.
set -euo pipefail
cd "$(dirname "$0")/.."

VERSION=$(sed -n 's/^#define PSA_VERSION[[:space:]]*"\(.*\)".*/\1/p' src/common.h | head -1)
[ -n "$VERSION" ] || { echo "cannot read PSA_VERSION from src/common.h"; exit 1; }

echo "[pkg] version $VERSION"

# 1. PS5 ELF (rebuild unless a fresh one is already present)
if [ ! -f ps5greenapple.elf ]; then
    echo "[pkg] building PS5 ELF (needs PS5_PAYLOAD_SDK)..."
    make
fi

# 2. icon0.png
mkdir -p build
if [ ! -f build/icon0.png ]; then
    make icon
fi

# 3. assemble the package tree
STAGE=build/homebrew-pkg/PS5GreenApple
rm -rf build/homebrew-pkg
mkdir -p "$STAGE/sce_sys" "$STAGE/tile/PS5GreenApple"

cp ps5greenapple.elf "$STAGE/eboot.elf"
cp build/icon0.png "$STAGE/sce_sys/icon0.png"
cp tile/index.html "$STAGE/tile/PS5GreenApple/index.html"
cp tile/README.md "$STAGE/tile/PS5GreenApple/README.md"

cat > "$STAGE/sce_sys/param.json" <<EOF
{
    "application_type": 1,
    "titleId": "GREEN00001",
    "titleName": "PS5GreenApple",
    "titleVersion": "$VERSION",
    "attribs": 2097152,
    "contentId": "IV0001-GREEN00001_00-PS5GREENAPPLE000",
    "iconPath": "sce_sys/icon0.png"
}
EOF

cat > "$STAGE/send-linux-macos.sh" <<'EOF'
#!/usr/bin/env bash
# Send PS5GreenApple to a jailbroken PS5 running an elfldr on port 9021.
# Usage: ./send-linux-macos.sh <PS5-IP>
set -e
IP=${1:?usage: send-linux-macos.sh <PS5-IP>}
command -v nc >/dev/null || { echo "netcat (nc) required"; exit 1; }
nc -q0 "$IP" 9021 < "$(dirname "$0")/eboot.elf"
echo "sent - the app should appear on the PS5"
EOF
chmod +x "$STAGE/send-linux-macos.sh"

cat > "$STAGE/send-windows.ps1" <<'EOF'
# Send PS5GreenApple to a jailbroken PS5 (needs ncat, e.g. from Nmap).
# Usage: .\send-windows.ps1 <PS5-IP>
param([Parameter(Mandatory=$true)][string]$IP)
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
ncat --send-only $IP 9021 < (Join-Path $here "eboot.elf")
Write-Host "sent - the app should appear on the PS5"
EOF

cat > "$STAGE/INSTALL.txt" <<EOF
PS5GreenApple v$VERSION - macOS-style desktop for jailbroken PS5 (FW 3.00-13.60)

THREE WAYS TO LAUNCH
A) ELF loader (needs a PC on the same network):
   1. jailbreak the PS5 with your usual WebKit exploit host
   2. ./send-linux-macos.sh <PS5-IP>          (linux/macOS)
      or .\send-windows.ps1 <PS5-IP>          (windows + ncat)
B) homebrew menu / FTP:
   copy this whole PS5GreenApple folder to
   /data/homebrew/PS5GreenApple/   (eboot.elf must sit at that path)
C) WebKit Autoloader (no PC):
   copy tile/PS5GreenApple/ onto a USB stick as
   PS5/exfathax/html/PS5GreenApple/  (or per your autoloader layout),
   open the exploit host with the stick inserted and pick the tile.

KEYS
  d-pad navigate | cross select | circle back | options menu
  touchpad = mouse pointer | USB/BT keyboard fully supported
DATA
  /data/PS5GreenApple/settings.ini

VERIFY
  sha256sum -c SHA256SUMS.txt
EOF

# 4. manifest + zip
( cd build/homebrew-pkg && find PS5GreenApple -type f -exec sha256sum {} \; > PS5GreenApple/SHA256SUMS.txt )
mkdir -p dist
OUT="dist/PS5GreenApple-v$VERSION-Homebrew-Package.zip"
rm -f "$OUT"
( cd build/homebrew-pkg && zip -q -r "../../$OUT" PS5GreenApple )
echo "[pkg] wrote $OUT"
sha256sum "$OUT"
