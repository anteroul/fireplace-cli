#!/usr/bin/env bash
# Build natively for Windows with MSYS2. Run from the "MSYS2 MINGW64" shell
# after installing the toolchain and ncurses:
#   pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-ncurses mingw-w64-x86_64-pkgconf
set -euo pipefail

PROJECT_NAME="fireplace"
CC="${CC:-gcc}"

if ! pkg-config --exists ncursesw; then
    echo "error: ncursesw not found. Install it with:" >&2
    echo "  pacman -S mingw-w64-x86_64-ncurses mingw-w64-x86_64-pkgconf" >&2
    exit 1
fi

echo "Building $PROJECT_NAME for Windows..."
# shellcheck disable=SC2046 # word splitting of pkg-config output is intended
$CC -std=c11 -Wall -Wextra -O2 \
    $(pkg-config --cflags ncursesw) \
    main.c terminfo.c \
    $(pkg-config --libs ncursesw) \
    -o "$PROJECT_NAME.exe"

echo "Build complete: ./$PROJECT_NAME.exe"
