#!/usr/bin/env bash
# Installs what `make build` needs: a C++20 compiler (g++ 11+), CMake 3.20+, git, make and the
# X11/OpenGL headers raylib is built against. Uses sudo when not run as root.
#
#   ./scripts/install-deps.sh            install
#   ./scripts/install-deps.sh --dry-run  only print the commands
#
# Supported (long-term releases):
#   Ubuntu 22.04, 24.04, 26.04            apt
#   Debian 12, 13                         apt
#   RHEL / Rocky / AlmaLinux 8, 9, 10     dnf   (8: g++ from gcc-toolset-13)
#   Fedora (current releases)             dnf
#   openSUSE Leap 15.6, 16.0, Tumbleweed  zypper (15.6: g++ 13 package)
#   Arch Linux and derivatives            pacman
set -euo pipefail

DRY_RUN=0
if [[ "${1:-}" == "--dry-run" ]]; then
    DRY_RUN=1
elif [[ $# -gt 0 ]]; then
    echo "usage: $0 [--dry-run]" >&2
    exit 2
fi

OS_RELEASE="${OS_RELEASE:-/etc/os-release}"
if [[ ! -r "$OS_RELEASE" ]]; then
    echo "install-deps: cannot read $OS_RELEASE, unknown distribution" >&2
    exit 1
fi
# shellcheck disable=SC1090
. "$OS_RELEASE"
ID="${ID:-unknown}"
ID_LIKE="${ID_LIKE:-}"
VERSION_ID="${VERSION_ID:-}"
PRETTY_NAME="${PRETTY_NAME:-$ID $VERSION_ID}"
MAJOR="${VERSION_ID%%.*}"

SUDO=""
if [[ $(id -u) -ne 0 ]]; then
    SUDO="sudo"
fi

run()
{
    echo "+ $*"
    if [[ $DRY_RUN -eq 0 ]]; then
        "$@"
    fi
}

warn_version()
{
    echo "install-deps: $PRETTY_NAME is not in the tested list ($1), trying anyway" >&2
}

is_like()
{
    [[ " $ID $ID_LIKE " == *" $1 "* ]]
}

CC_HINT=""
CXX_HINT=""

if is_like ubuntu || is_like debian; then
    if [[ ("$ID" == "ubuntu" && -n "$MAJOR" && "$MAJOR" -lt 22) ||
        ("$ID" == "debian" && -n "$MAJOR" && "$MAJOR" -lt 12) ]]; then
        echo "install-deps: $PRETTY_NAME has g++ older than 11; use Ubuntu 22.04+ or Debian 12+" >&2
        exit 1
    fi
    case "$ID:$MAJOR" in
        ubuntu:22 | ubuntu:24 | ubuntu:26 | debian:12 | debian:13) ;;
        *) warn_version "Ubuntu 22.04/24.04/26.04, Debian 12/13" ;;
    esac
    run $SUDO apt-get update
    run $SUDO apt-get install -y build-essential cmake git \
        libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
elif [[ "$ID" == "fedora" ]]; then
    run $SUDO dnf install -y gcc-c++ make cmake git \
        libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel mesa-libGL-devel
elif is_like rhel || is_like centos; then
    CXX_PACKAGE="gcc-c++"
    case "$MAJOR" in
        8)
            CXX_PACKAGE="gcc-toolset-13-gcc-c++"
            CC_HINT="/opt/rh/gcc-toolset-13/root/usr/bin/gcc"
            CXX_HINT="/opt/rh/gcc-toolset-13/root/usr/bin/g++"
            ;;
        9 | 10) ;;
        *) warn_version "RHEL / Rocky / AlmaLinux 8, 9, 10" ;;
    esac
    run $SUDO dnf install -y "$CXX_PACKAGE" make cmake git \
        libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel mesa-libGL-devel
elif is_like suse || is_like opensuse; then
    CXX_PACKAGE="gcc-c++"
    case "$ID:$MAJOR" in
        opensuse-leap:15)
            CXX_PACKAGE="gcc13-c++"
            CC_HINT="gcc-13"
            CXX_HINT="g++-13"
            ;;
        opensuse-leap:16 | opensuse-tumbleweed:*) ;;
        *) warn_version "openSUSE Leap 15.6, 16.0, Tumbleweed" ;;
    esac
    run $SUDO zypper --non-interactive install "$CXX_PACKAGE" make cmake git \
        libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel Mesa-libGL-devel
elif is_like arch; then
    run $SUDO pacman -S --needed --noconfirm base-devel cmake git \
        libx11 libxrandr libxinerama libxcursor libxi mesa
else
    echo "install-deps: $ID is not supported. Install by hand: g++ 11+, CMake 3.20+, git, make," >&2
    echo "  and the development headers of X11, Xrandr, Xinerama, Xcursor, Xi and OpenGL." >&2
    exit 1
fi

if [[ $DRY_RUN -eq 1 ]]; then
    if [[ -n "$CXX_HINT" ]]; then
        echo "then build with: CC=$CC_HINT CXX=$CXX_HINT make build"
    fi
    exit 0
fi

at_least()
{
    [[ "$(printf '%s\n%s\n' "$2" "$1" | sort -V | head -n1)" == "$2" ]]
}

CXX_CHECK="${CXX_HINT:-g++}"
GXX_VERSION="$("$CXX_CHECK" -dumpfullversion -dumpversion 2>/dev/null || echo 0)"
CMAKE_VERSION="$(cmake --version 2>/dev/null | head -n1 | awk '{print $3}')"
CMAKE_VERSION="${CMAKE_VERSION:-0}"

ok=1
if ! at_least "$GXX_VERSION" 11; then
    echo "install-deps: $CXX_CHECK is $GXX_VERSION, need 11 or newer" >&2
    ok=0
fi
if ! at_least "$CMAKE_VERSION" 3.20; then
    echo "install-deps: cmake is $CMAKE_VERSION, need 3.20 or newer" >&2
    ok=0
fi
if [[ $ok -eq 0 ]]; then
    exit 1
fi

echo "install-deps: ready — $CXX_CHECK $GXX_VERSION, cmake $CMAKE_VERSION"
if [[ -n "$CXX_HINT" ]]; then
    echo "build with: CC=$CC_HINT CXX=$CXX_HINT make build"
    echo "(once; if build/ already exists from another compiler, run make clean first)"
else
    echo "build with: make build"
fi
