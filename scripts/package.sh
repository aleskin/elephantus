#!/usr/bin/env bash
# Packs a release build into dist/: the game, assets/, README.md, CHANGELOG.md and the licenses.
#
#   scripts/package.sh BUILD_DIR PLATFORM
#
# PLATFORM: linux-x86_64 (-> .tar.gz) or windows-x86_64 (-> .zip, needs zip).
# Prints the path of the archive.
set -euo pipefail

if [[ $# -ne 2 ]]; then
    echo "usage: $0 BUILD_DIR linux-x86_64|windows-x86_64" >&2
    exit 2
fi
build="$1"
platform="$2"

root="$(cd "$(dirname "$0")/.." && pwd)"
version="$(tr -d '[:space:]' < "$root/Makefile.version")"
name="elephantus-$version-$platform"
dist="$root/dist"

case "$platform" in
    linux-*) exe="circus_elephant" ;;
    windows-*) exe="circus_elephant.exe" ;;
    *)
        echo "package: unknown platform $platform" >&2
        exit 2
        ;;
esac
if [[ ! -f "$build/$exe" ]]; then
    echo "package: no $build/$exe, build it first" >&2
    exit 1
fi

rm -rf "${dist:?}/$name" "$dist/$name.tar.gz" "$dist/$name.zip"
mkdir -p "$dist/$name"
cp "$build/$exe" "$dist/$name/"
cp -r "$root/assets" "$dist/$name/"
cp "$root/README.md" "$root/CHANGELOG.md" "$root/LICENSE" "$root/THIRD_PARTY_NOTICES.md" "$dist/$name/"

cd "$dist"
case "$platform" in
    linux-*)
        tar -czf "$name.tar.gz" "$name"
        echo "$dist/$name.tar.gz"
        ;;
    windows-*)
        zip -qr "$name.zip" "$name"
        echo "$dist/$name.zip"
        ;;
esac
