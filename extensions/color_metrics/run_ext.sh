#!/bin/sh
# Launch the extension binary with the local SDL3 runtime path.
# Set SLK_COLOR_METRIC to oklch, cielch, cmc:2:1, etc.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
BIN="$ROOT/../bin/SLK_img2pix_ext"
SDLK_LIBDIR="${SLK_SDL3_LIBDIR:-$HOME/Downloads/slk-img2pixel-win64 (Copy)/softlk-tools/deps/usr/lib/x86_64-linux-gnu}"

if [ ! -x "$BIN" ]; then
   echo "Missing $BIN; run 'make -C extensions/color_metrics -j4' first." >&2
   exit 1
fi

LD_LIBRARY_PATH="$SDLK_LIBDIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" exec "$BIN" "$@"
