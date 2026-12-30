#!/usr/bin/env bash
# Prints the text of a GitHub release: how to start the game and the CHANGELOG.md section.
#
#   scripts/release-notes.sh VERSION      (VERSION like 0.0.2)
set -euo pipefail

if [[ $# -ne 1 ]]; then
    echo "usage: $0 VERSION" >&2
    exit 2
fi
version="$1"
root="$(cd "$(dirname "$0")/.." && pwd)"

section="$(awk -v head="## [$version]" '
    index($0, head) == 1 { on = 1; next }
    on && (/^## \[/ || /^---$/) { exit }
    on { print }
' "$root/CHANGELOG.md")"
if [[ -z "${section//[[:space:]]/}" ]]; then
    echo "release-notes: no section [$version] in CHANGELOG.md" >&2
    exit 1
fi

cat <<EOF
- **Windows**: \`elephantus-$version-windows-x86_64.msi\` - the installer: double click it, and the
  elephant is on the desktop and in the Start menu. No administrator needed. The game is not signed yet, so
  Windows may say "Windows protected your PC": press **More info**, then **Run anyway**.
- **Windows without installing**: \`elephantus-$version-windows-x86_64.zip\`, unpack, double click
  \`circus_elephant.exe\`.
- **Ubuntu, Debian, Mint**: \`elephantus-$version-linux-x86_64.deb\`, download and run
  \`sudo apt install ./elephantus-$version-linux-x86_64.deb\` in that folder; the elephant is in the
  application menu. Ubuntu 22.04, Debian 12 or newer.
- **Fedora, openSUSE**: \`elephantus-$version-linux-x86_64.rpm\`, the same with \`sudo dnf install\` or
  \`sudo zypper install\`; the package is not signed, zypper asks about it - choose to ignore.
- **Any other Linux**: \`elephantus-$version-linux-x86_64.tar.gz\`, unpack, run \`./circus_elephant\`
  (needs X11 and OpenGL, present on any desktop).

In the unpacked archives keep \`assets/\` next to the game.
$section
EOF
