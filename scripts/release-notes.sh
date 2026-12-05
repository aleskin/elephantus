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
Download the archive for your system, unpack it and start the game:

- **Windows**: \`elephantus-$version-windows-x86_64.zip\`, double click \`circus_elephant.exe\`.
- **Linux**: \`elephantus-$version-linux-x86_64.tar.gz\`, run \`./circus_elephant\`
  (needs X11 and OpenGL, present on any desktop).

Keep \`assets/\` next to the game.
$section
EOF
