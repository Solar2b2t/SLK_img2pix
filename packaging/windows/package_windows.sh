#!/bin/sh
# Packages prebuilt Windows binaries and their MinGW runtime DLLs into a
# portable ZIP archive.
#
# Required environment:
#   SDL3_DLL=/path/to/SDL3.dll
#   MINGW_PREFIX=/path/to/ucrt64    (MSYS2 UCRT64 prefix)
#   MINGW_BIN=/path/to/mingw/bin    (optional override for runtime DLLs)
# Optional environment:
#   SLK_BIN_DIR=/path/to/dir        (default: ../bin)
#   SLK_NON_MINGW=1                 (explicitly opt out of requiring MinGW runtime DLLs)
#   SLK_VERSION=1.6
#   SLK_WIN_ARCH=x86_64
#   SLK_DIST_DIR=<repo>/dist
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
VERSION="${SLK_VERSION:-1.6}"
ARCH="${SLK_WIN_ARCH:-x86_64}"
OUTPUT_DIR="${SLK_DIST_DIR:-$ROOT/dist}"
BIN_DIR="${SLK_BIN_DIR:-$ROOT/../bin}"
PKG_NAME="SLK_img2pix-${VERSION}-windows-${ARCH}"
PKG_DIR="$OUTPUT_DIR/$PKG_NAME"
NON_MINGW=0
case "${SLK_NON_MINGW:-0}" in
   1|true|TRUE|yes|YES) NON_MINGW=1 ;;
esac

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
if ! command -v zip >/dev/null 2>&1; then
   echo "zip is required to create $PKG_NAME.zip." >&2
   exit 1
fi

rm -rf "$PKG_DIR"
mkdir -p "$PKG_DIR/palettes"
cp "$BIN_DIR/SLK_img2pix.exe" "$BIN_DIR/SLK_img2pix_cmd.exe" "$PKG_DIR/"
cp "$SDL3_DLL" "$PKG_DIR/SDL3.dll"

if [ "$NON_MINGW" -eq 1 ]; then
   echo "SLK_NON_MINGW=1: not bundling MinGW runtime DLLs." >&2
else
   if [ -z "${MINGW_BIN:-}" ] && [ -n "${MINGW_PREFIX:-}" ]; then
      MINGW_BIN="$MINGW_PREFIX/bin"
   fi
   if [ -z "${MINGW_BIN:-}" ] || [ ! -d "$MINGW_BIN" ]; then
      echo "Set MINGW_PREFIX or MINGW_BIN to the MinGW runtime DLL directory, or set SLK_NON_MINGW=1 for a non-MinGW build." >&2
      exit 1
   fi
   if [ -z "${MINGW_PREFIX:-}" ]; then
      MINGW_PREFIX=$(CDPATH= cd -- "$MINGW_BIN/.." && pwd)
   fi
   case "$ARCH" in
      i?86|x86) GCC_RT_DLL=libgcc_s_sjlj-1.dll ;;
      *) GCC_RT_DLL=libgcc_s_seh-1.dll ;;
   esac
   missing=""
   for dll in libgomp-1.dll "$GCC_RT_DLL" libstdc++-6.dll libwinpthread-1.dll libiconv-2.dll libcharset-1.dll; do
      if [ ! -f "$MINGW_BIN/$dll" ]; then
         missing="$missing $dll"
      fi
   done
   if [ -n "$missing" ]; then
      echo "Missing required MinGW runtime DLL(s) in $MINGW_BIN:$missing" >&2
      echo "Provide the full MinGW runtime DLL set or set SLK_NON_MINGW=1 for a non-MinGW build." >&2
      exit 1
   fi
   ICONV_LICENSE=""
   for license in \
      "$MINGW_PREFIX/share/licenses/libiconv/COPYING.LIB" \
      "$MINGW_PREFIX/share/licenses/libiconv/COPYING" \
      "$MINGW_PREFIX/share/doc/libiconv/COPYING.LIB"; do
      if [ -s "$license" ]; then
         ICONV_LICENSE="$license"
         break
      fi
   done
   if [ -z "$ICONV_LICENSE" ]; then
      echo "Could not find the libiconv license under $MINGW_PREFIX/share." >&2
      exit 1
   fi
   for dll in libgomp-1.dll "$GCC_RT_DLL" libstdc++-6.dll libwinpthread-1.dll libiconv-2.dll libcharset-1.dll; do
      cp "$MINGW_BIN/$dll" "$PKG_DIR/"
   done
   mkdir -p "$PKG_DIR/licenses"
   cp "$ICONV_LICENSE" "$PKG_DIR/licenses/libiconv-COPYING.LIB"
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
rm -f "$ZIP"
(cd "$OUTPUT_DIR" && zip -qr "$PKG_NAME.zip" "$PKG_NAME")
if [ ! -s "$ZIP" ]; then
   echo "Failed to create $ZIP" >&2
   exit 1
fi
echo "Windows package: $ZIP"
