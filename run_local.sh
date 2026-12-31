#!/bin/sh
# Local launcher for the development build.
# Uses the prebuilt SDL3 runtime from the local dependency bundle; override
# SLK_SDL3_LIBDIR when testing a packaged/release build.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
BIN="$ROOT/../bin/SLK_img2pix"
SDLK_LIBDIR="${SLK_SDL3_LIBDIR:-$HOME/Downloads/slk-img2pixel-win64 (Copy)/softlk-tools/deps/usr/lib/x86_64-linux-gnu}"

if [ ! -x "$BIN" ]; then
   echo "Missing $BIN; run 'make -j4' from $ROOT first." >&2
   exit 1
fi

LD_LIBRARY_PATH="$SDLK_LIBDIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" exec "$BIN" "$@"
