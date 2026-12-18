#!/bin/sh
set -eu
cd "$(dirname "$0")"
if command -v sdl2-config >/dev/null; then
  set -- $(sdl2-config --cflags --libs)
elif [ "$(uname)" = Darwin ]; then
  prefix="$(brew --prefix sdl2 2>/dev/null || true)"
  if [ ! -f "$prefix/include/SDL2/SDL.h" ]; then echo 'Install SDL2 with brew install sdl2' >&2; exit 1; fi
  set -- "-I$prefix/include/SDL2" "-L$prefix/lib" -lSDL2
else
  set -- -l:libSDL2-2.0.so.0
fi
"${CXX:-c++}" -std=c++17 -O3 -Wall -Wextra VirtualNES.cpp -o VirtualNES "$@"
