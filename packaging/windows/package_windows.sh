#!/bin/sh
# UNVERIFIED Windows packaging template. Prepared on Linux; not executed
# against a Windows build or clean Windows VM. Expects prebuilt Windows
# binaries and SDL3/runtime DLLs. Produces a portable ZIP directory.
#
# Required environment:
#   SDL3_DLL=/path/to/SDL3.dll
# Optional environment:
#   SLK_BIN_DIR=/path/to/dir        (default: ../bin)
#   MINGW_BIN=/path/to/mingw/bin    (adds libgomp/libgcc/libstdc++/winpthread DLLs if found)
#   SLK_VERSION=1.6
#   SLK_DIST_DIR=<repo>/dist
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
VERSION="${SLK_VERSION:-1.6}"
ARCH="${SLK_WIN_ARCH:-x86_64}"
OUTPUT_DIR="${SLK_DIST_DIR:-$ROOT/dist}"
BIN_DIR="${SLK_BIN_DIR:-$ROOT/../bin}"
PKG_NAME="SLK_img2pix-${VERSION}-windows-${ARCH}"
PKG_DIR="$OUTPUT_DIR/$PKG_NAME"

echo "UNVERIFIED: Windows packaging has not been tested on Windows." >&2

for exe in SLK_img2pix.exe SLK_img2pix_cmd.exe; do
   if [ ! -f "$BIN_DIR/$exe" ]; then
      echo "Missing $BIN_DIR/$exe; run scripts/windows.sh with a Windows SDL3 build first." >&2
      exit 1
   fi
done
if [ -z "${SDL3_DLL:-}" ] || [ ! -f "$SDL3_DLL" ]; then
   echo "Set SDL3_DLL to the Windows SDL3.dll to bundle." >&2
   exit 1
fi

rm -rf "$PKG_DIR"
mkdir -p "$PKG_DIR/palettes"
cp "$BIN_DIR/SLK_img2pix.exe" "$BIN_DIR/SLK_img2pix_cmd.exe" "$PKG_DIR/"
cp "$SDL3_DLL" "$PKG_DIR/SDL3.dll"

if [ -n "${MINGW_BIN:-}" ]; then
   for dll in libgomp-1.dll libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll; do
      if [ -f "$MINGW_BIN/$dll" ]; then
         cp "$MINGW_BIN/$dll" "$PKG_DIR/"
      fi
   done
fi

if [ -d "$ROOT/resources/palettes" ]; then
   cp "$ROOT"/resources/palettes/*.gpl "$PKG_DIR/palettes/" 2>/dev/null || true
fi
for doc in README.md MANUAL.md LUA_SCRIPTING.md LICENSE THIRD_PARTY_NOTICES.md; do
   if [ -f "$ROOT/$doc" ]; then
      cp "$ROOT/$doc" "$PKG_DIR/$doc"
   fi
done

ZIP="$OUTPUT_DIR/$PKG_NAME.zip"
if command -v zip >/dev/null 2>&1; then
   (cd "$OUTPUT_DIR" && zip -qr "$PKG_NAME.zip" "$PKG_NAME")
else
   tar -C "$OUTPUT_DIR" -czf "$OUTPUT_DIR/$PKG_NAME.tar.gz" "$PKG_NAME"
   echo "zip unavailable; wrote $OUTPUT_DIR/$PKG_NAME.tar.gz" >&2
fi
echo "UNVERIFIED Windows package directory: $PKG_DIR"
