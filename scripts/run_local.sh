#!/bin/sh
# Local launcher for the development build.
# Uses the vendored SDL3 runtime by default; override SLK_SDL3_LIBDIR when
# testing a packaged/release build.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BIN="${SLK_BIN:-$ROOT/../bin/SLK_img2pix}"

if [ -z "${SLK_SDL3_LIBDIR:-}" ]; then
   for candidate in \
      "$ROOT/third_party/sdl3/lib/$(uname -m)-linux-gnu" \
      "$ROOT/third_party/sdl3/lib" \
      "$ROOT/third_party/sdl3/lib/x86_64-linux-gnu"; do
      if [ -d "$candidate" ]; then
         SLK_SDL3_LIBDIR="$candidate"
         break
      fi
   done
fi

if [ ! -x "$BIN" ]; then
   echo "Missing $BIN; run 'make -j4' from $ROOT first." >&2
   exit 1
fi

if [ -n "${SLK_SDL3_LIBDIR:-}" ]; then
   LD_LIBRARY_PATH="$SLK_SDL3_LIBDIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" exec "$BIN" "$@"
else
   exec "$BIN" "$@"
fi
