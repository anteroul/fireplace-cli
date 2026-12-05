#!/bin/sh
# For macOS and FreeBSD/OpenBSD builds
set -eu

PROJECT_NAME="fireplace"
CC="${CC:-cc}"

echo "Building $PROJECT_NAME for $(uname -s)..."
$CC -std=c11 -Wall -Wextra -O2 \
    main.c terminfo.c \
    -lncurses -o "$PROJECT_NAME"

echo "Build complete: ./$PROJECT_NAME"
