#!/usr/bin/env bash
# Packs the unpacked Windows release (scripts/package.sh) into an installer: the game, a shortcut on
# the desktop and one in the Start menu. Runs on Linux, needs wixl (Ubuntu package `wixl`).
#
#   scripts/package-msi.sh DIR                (dist/elephantus-0.1.3-windows-x86_64 -> the same name with .msi)
#   scripts/package-msi.sh DIR VERSION OUT    the same files as another version, to try an upgrade
set -euo pipefail

if [[ ($# -ne 1 && $# -ne 3) || ! -f "$1/circus_elephant.exe" ]]; then
    echo "usage: $0 DIR [VERSION OUT.msi] (DIR with circus_elephant.exe and assets/)" >&2
    exit 2
fi
dir="$(cd "$1" && pwd)"
root="$(cd "$(dirname "$0")/.." && pwd)"
version="${2:-$(tr -d '[:space:]' < "$root/Makefile.version")}"
out="${3:-$dir.msi}"

files="$(mktemp --suffix=.wxs)"
trap 'rm -f "$files"' EXIT
(cd "$dir" && find . -type f | sed 's|^\./||' | LC_ALL=C sort) |
    wixl-heat --prefix "" --var var.SourceDir --win64 --directory-ref INSTALLDIR --component-group Files > "$files"

wixl --arch x64 -D "Version=$version" -D "SourceDir=$dir" -D "Win64=yes" \
    -D "PackagingDir=$root/packaging/windows" -o "$out" "$root/packaging/windows/elephantus.wxs" "$files"
echo "$out"
