#!/bin/sh
# UNVERIFIED macOS packaging script. Prepared on Linux and exercised only by
# static checks; it has not been executed on macOS. Expects a macOS build of
# bin/SLK_img2pix and bundles SDL3/libomp dylibs, rewriting their install names
# so the .app can run on a clean machine without Homebrew.
#
# Optional environment:
#   SLK_BIN_DIR=/path/to/bin       (default: ../bin)
#   SDL3_DYLIB=/path/to/libSDL3.dylib
#   LIBOMP_DYLIB=/path/to/libomp.dylib
#   SLK_VERSION=1.6
#   SLK_MAC_ARCH=arm64
#   SLK_DIST_DIR=<repo>/dist
#   SLK_CODESIGN_IDENTITY=Developer ID Application: ...
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
VERSION="${SLK_VERSION:-1.6}"
ARCH="${SLK_MAC_ARCH:-$(uname -m)}"
OUTPUT_DIR="${SLK_DIST_DIR:-$ROOT/dist}"
BIN_DIR="${SLK_BIN_DIR:-$ROOT/../bin}"
PKG_NAME="SLK_img2pix-${VERSION}-macos-${ARCH}"
APP_DIR="$OUTPUT_DIR/$PKG_NAME/SLK_img2pix.app"

echo "UNVERIFIED: macOS packaging has not been tested on macOS." >&2

if [ ! -x "$BIN_DIR/SLK_img2pix" ]; then
   echo "Missing $BIN_DIR/SLK_img2pix; run scripts/macos.sh | make -f - or build with CMake on macOS first." >&2
   exit 1
fi

if [ -z "${SDL3_DYLIB:-}" ] && command -v brew >/dev/null 2>&1; then
   sdl3_prefix=$(brew --prefix sdl3 2>/dev/null || true)
   if [ -n "$sdl3_prefix" ] && [ -f "$sdl3_prefix/lib/libSDL3.dylib" ]; then
      SDL3_DYLIB="$sdl3_prefix/lib/libSDL3.dylib"
   fi
fi
if [ -z "${LIBOMP_DYLIB:-}" ] && command -v brew >/dev/null 2>&1; then
   omp_prefix=$(brew --prefix libomp 2>/dev/null || true)
   if [ -n "$omp_prefix" ] && [ -f "$omp_prefix/lib/libomp.dylib" ]; then
      LIBOMP_DYLIB="$omp_prefix/lib/libomp.dylib"
   fi
fi

if command -v otool >/dev/null 2>&1; then
   if [ -z "${SDL3_DYLIB:-}" ]; then
      dep=$(otool -L "$BIN_DIR/SLK_img2pix" | awk '/libSDL3.*\.dylib/ {print $1; exit}')
      if [ -n "$dep" ] && [ -f "$dep" ]; then
         SDL3_DYLIB="$dep"
      fi
   fi
   if [ -z "${LIBOMP_DYLIB:-}" ]; then
      dep=$(otool -L "$BIN_DIR/SLK_img2pix" | awk '/libomp.*\.dylib/ {print $1; exit}')
      if [ -n "$dep" ] && [ -f "$dep" ]; then
         LIBOMP_DYLIB="$dep"
      fi
   fi
fi

rm -rf "$OUTPUT_DIR/$PKG_NAME"
mkdir -p "$APP_DIR/Contents/MacOS" "$APP_DIR/Contents/Resources" \
         "$APP_DIR/Contents/Frameworks" "$APP_DIR/Contents/Resources/palettes"

cp "$BIN_DIR/SLK_img2pix" "$APP_DIR/Contents/MacOS/SLK_img2pix.bin"
chmod +x "$APP_DIR/Contents/MacOS/SLK_img2pix.bin"
cp "$ROOT/resources/macos/Info.plist" "$APP_DIR/Contents/Info.plist"
cp "$ROOT/resources/macos/icon.icns" "$APP_DIR/Contents/Resources/SLK_img2pix.icns"
if [ -x "$BIN_DIR/SLK_img2pix_cmd" ]; then
   cp "$BIN_DIR/SLK_img2pix_cmd" "$APP_DIR/Contents/MacOS/SLK_img2pix_cmd"
   chmod +x "$APP_DIR/Contents/MacOS/SLK_img2pix_cmd"
fi

if [ -n "${SDL3_DYLIB:-}" ] && [ -f "$SDL3_DYLIB" ]; then
   cp -L "$SDL3_DYLIB" "$APP_DIR/Contents/Frameworks/libSDL3.dylib"
else
   echo "Warning: SDL3 dylib not found; app will require SDL3 at runtime." >&2
fi
if [ -n "${LIBOMP_DYLIB:-}" ] && [ -f "$LIBOMP_DYLIB" ]; then
   cp -L "$LIBOMP_DYLIB" "$APP_DIR/Contents/Frameworks/libomp.dylib"
else
   echo "Warning: libomp dylib not found; app will require libomp at runtime." >&2
fi
chmod 755 "$APP_DIR"/Contents/Frameworks/*.dylib 2>/dev/null || true

dep_matches_bundle_lib()
{
   dep_base=$(basename "$1")
   lib_base="$2"
   [ "$dep_base" = "$lib_base" ] && return 0
   case "$dep_base" in
      libSDL3*.dylib) [ "$lib_base" = "libSDL3.dylib" ] ;;
      libomp*.dylib) [ "$lib_base" = "libomp.dylib" ] ;;
      *) return 1 ;;
   esac
}

rewrite_dependencies()
{
   target="$1"
   [ -f "$target" ] || return 0
   if ! command -v otool >/dev/null 2>&1 || ! command -v install_name_tool >/dev/null 2>&1; then
      return 0
   fi
   deps=$(otool -L "$target" | awk 'NR>1 {print $1}')
   for dep in $deps; do
      for lib in "$APP_DIR"/Contents/Frameworks/*.dylib; do
         [ -f "$lib" ] || continue
         if dep_matches_bundle_lib "$dep" "$(basename "$lib")"; then
            install_name_tool -change "$dep" "@rpath/$(basename "$lib")" "$target" 2>/dev/null || true
         fi
      done
   done
}

if command -v install_name_tool >/dev/null 2>&1; then
   for dylib in "$APP_DIR"/Contents/Frameworks/*.dylib; do
      [ -f "$dylib" ] || continue
      rewrite_dependencies "$dylib"
      install_name_tool -id "@rpath/$(basename "$dylib")" "$dylib" 2>/dev/null || true
   done
   for exe in "$APP_DIR/Contents/MacOS/SLK_img2pix.bin" "$APP_DIR/Contents/MacOS/SLK_img2pix_cmd"; do
      [ -f "$exe" ] || continue
      rewrite_dependencies "$exe"
      install_name_tool -add_rpath "@executable_path/../Frameworks" "$exe" 2>/dev/null || true
   done
fi

cat > "$APP_DIR/Contents/MacOS/SLK_img2pix" <<'LAUNCH'
#!/bin/sh
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
DYLD_LIBRARY_PATH="$HERE/../Frameworks${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}"
export DYLD_LIBRARY_PATH
exec "$HERE/SLK_img2pix.bin" "$@"
LAUNCH
chmod +x "$APP_DIR/Contents/MacOS/SLK_img2pix"

if [ -d "$ROOT/resources/palettes" ]; then
   cp "$ROOT"/resources/palettes/*.gpl "$APP_DIR/Contents/Resources/palettes/" 2>/dev/null || true
fi
for doc in README.md MANUAL.md LUA_SCRIPTING.md LICENSE THIRD_PARTY_NOTICES.md; do
   if [ -f "$ROOT/$doc" ]; then
      cp "$ROOT/$doc" "$APP_DIR/Contents/Resources/$doc"
   fi
done

if command -v codesign >/dev/null 2>&1; then
   if [ -n "${SLK_CODESIGN_IDENTITY:-}" ]; then
      for f in "$APP_DIR"/Contents/Frameworks/*.dylib \
               "$APP_DIR/Contents/MacOS/SLK_img2pix.bin" \
               "$APP_DIR/Contents/MacOS/SLK_img2pix_cmd"; do
         [ -f "$f" ] || continue
         codesign --force --options runtime --timestamp --sign "$SLK_CODESIGN_IDENTITY" "$f" 2>/dev/null || \
            echo "codesign failed for $f; app remains unsigned." >&2
      done
      codesign --force --options runtime --timestamp --sign "$SLK_CODESIGN_IDENTITY" "$APP_DIR" 2>/dev/null || \
         echo "codesign failed; app remains unsigned." >&2
   else
      for f in "$APP_DIR"/Contents/Frameworks/*.dylib \
               "$APP_DIR/Contents/MacOS/SLK_img2pix.bin" \
               "$APP_DIR/Contents/MacOS/SLK_img2pix_cmd"; do
         [ -f "$f" ] || continue
         codesign --force --sign - "$f" 2>/dev/null || true
      done
      codesign --force --sign - "$APP_DIR" 2>/dev/null || true
   fi
fi

TARBALL="$OUTPUT_DIR/$PKG_NAME.tar.gz"
tar -C "$OUTPUT_DIR/$PKG_NAME" -czf "$TARBALL" "SLK_img2pix.app"
ZIP="$OUTPUT_DIR/$PKG_NAME.zip"
rm -f "$ZIP"
if command -v ditto >/dev/null 2>&1; then
   ditto -c -k --sequesterRsrc --keepParent "$APP_DIR" "$ZIP"
elif command -v zip >/dev/null 2>&1; then
   (cd "$OUTPUT_DIR/$PKG_NAME" && zip -qry "$ZIP" "SLK_img2pix.app")
else
   echo "Warning: neither ditto nor zip found; only $TARBALL was written." >&2
fi
echo "UNVERIFIED macOS package: $TARBALL${ZIP:+ $ZIP}"
