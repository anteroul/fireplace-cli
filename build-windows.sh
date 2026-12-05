#!/usr/bin/env bash
# Requires MinGW / MSYS2 with PDCurses:
#   pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-pdcurses
set -euo pipefail

PROJECT_NAME="fireplace"
CC="${CC:-gcc}"

echo "Building $PROJECT_NAME for Windows..."
$CC -std=c11 -Wall -Wextra -O2 \
    main.c terminfo.c \
    -lpdcurses -o "$PROJECT_NAME.exe"

echo "Build complete: ./$PROJECT_NAME.exe"
