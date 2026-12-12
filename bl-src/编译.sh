#!/bin/sh
# Linux / macOS 下编译 B.L.
set -e
cd "$(dirname "$0")"
gcc -std=c99 -O2 -Wall -Wextra -o bl main.c value.c lexer.c parser.c interp.c
echo "编译好了：./bl"
echo "试试：./bl ../examples/hello.bl"