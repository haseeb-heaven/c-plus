#!/bin/sh
# install_deps.sh -- install the optional native dependencies used by the
# C+ examples (raylib, SDL3, Nuklear's SDL3 renderer, stb, miniaudio...).
#
# Nuklear, microui, stb and miniaudio are already vendored in this repo; this
# script only installs the platform libraries C+ cannot ship itself:
#   - LLVM/Clang to build the C+ compiler
#   - SDL3 (window/input/audio) and raylib (2D/3D graphics)
#   - cmake/ninja/zstd for the build and packaging
#
# Usage: sh tools/install_deps.sh
set -u

OS=$(uname -s)
case "$OS" in
Darwin)
    if ! command -v brew >/dev/null 2>&1; then
        echo "Homebrew is required: https://brew.sh" >&2
        exit 1
    fi
    echo "Installing with Homebrew..."
    brew install llvm cmake ninja raylib sdl3 zstd || exit 1
    ;;
Linux)
    SUDO=""
    if [ "$(id -u)" -ne 0 ]; then
        SUDO="sudo"
    fi
    if command -v apt-get >/dev/null 2>&1; then
        echo "Installing with apt-get..."
        $SUDO apt-get update || exit 1
        $SUDO apt-get install -y clang llvm-dev libclang-dev cmake \
            ninja-build libsdl3-dev libraylib-dev zstd || exit 1
    elif command -v pacman >/dev/null 2>&1; then
        echo "Installing with pacman..."
        $SUDO pacman -S --needed --noconfirm clang llvm cmake ninja sdl3 \
            raylib zstd || exit 1
    else
        echo "Unsupported distribution. Install manually: clang, LLVM dev" >&2
        echo "libraries, cmake, ninja, SDL3, raylib, zstd." >&2
        exit 1
    fi
    ;;
MINGW*|MSYS*|CYGWIN*|Windows_NT)
    if ! command -v choco >/dev/null 2>&1; then
        echo "Chocolatey is required: https://chocolatey.org/install" >&2
        exit 1
    fi
    echo "Installing with Chocolatey..."
    for pkg in llvm cmake ninja zstd; do
        choco install -y "$pkg" || {
            echo "warning: choco package '$pkg' unavailable" >&2
        }
    done
    # SDL3 is only needed by the Nuklear/microui examples.  raylib is bundled
    # in third_party/raylib and does not need a system install.
    choco install -y sdl3 2>/dev/null ||
        echo "warning: choco package 'sdl3' unavailable; install SDL3 manually" >&2
    ;;
*)
    echo "Unsupported OS: $OS" >&2
    exit 1
    ;;
esac

echo "Dependencies installed. Nuklear/microui/stb/miniaudio are vendored."
