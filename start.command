#!/bin/sh
set -eu
# Resolve a relative ROM path before changing directories.
base=$(CDPATH= cd "$(dirname "$0")" && pwd)
if [ ! -x "$base/VirtualNES" ] || [ "$base/VirtualNES.cpp" -nt "$base/VirtualNES" ] || [ "$base/build.sh" -nt "$base/VirtualNES" ]; then
  sh "$base/build.sh"
fi
exec "$base/VirtualNES" "$@"
