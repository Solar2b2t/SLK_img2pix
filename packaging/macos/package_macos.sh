#!/bin/sh
# UNVERIFIED macOS packaging template. Prepared on Linux; not executed on
# macOS. Expects a macOS build of bin/SLK_img2pix and optional bundled
# SDL3/libomp dylibs. Produces a portable .app directory/archive.
#
# Optional environment:
#   SLK_BIN_DIR=/path/to/bin       (default: ../bin)
#   SDL3_DYLIB=/path/to/libSDL3.dylib
#   LIBOMP_DYLIB=/path/to/libomp.dylib
#   SLK_VERSION=1.6
#   SLK_MAC_ARCH=arm64
#   SLK_DIST_DIR=<repo>/dist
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
   echo "Missing $BIN_DIR/SLK_img2pix; run scripts/macos.sh | make -f - on macOS first." >&2
   exit 1
fi

rm -rf "$OUTPUT_DIR/$PKG_NAME"
mkdir -p "$APP_DIR/Contents/MacOS" "$APP_DIR/Contents/Resources" \
         "$APP_DIR/Contents/Frameworks" "$APP_DIR/Contents/Resources/palettes"

cp "$BIN_DIR/SLK_img2pix" "$APP_DIR/Contents/MacOS/SLK_img2pix.bin"
cp "$ROOT/resources/macos/Info.plist" "$APP_DIR/Contents/Info.plist"
cp "$ROOT/resources/macos/icon.icns" "$APP_DIR/Contents/Resources/SLK_img2pix.icns"
if [ -x "$BIN_DIR/SLK_img2pix_cmd" ]; then
   cp "$BIN_DIR/SLK_img2pix_cmd" "$APP_DIR/Contents/MacOS/SLK_img2pix_cmd"
fi

if [ -n "${SDL3_DYLIB:-}" ] && [ -f "$SDL3_DYLIB" ]; then
   cp "$SDL3_DYLIB" "$APP_DIR/Contents/Frameworks/"
fi
if [ -n "${LIBOMP_DYLIB:-}" ] && [ -f "$LIBOMP_DYLIB" ]; then
   cp "$LIBOMP_DYLIB" "$APP_DIR/Contents/Frameworks/"
fi

if command -v install_name_tool >/dev/null 2>&1; then
   install_name_tool -add_rpath @executable_path/../Frameworks \
      "$APP_DIR/Contents/MacOS/SLK_img2pix.bin" 2>/dev/null || true
   if [ -f "$APP_DIR/Contents/MacOS/SLK_img2pix_cmd" ]; then
      install_name_tool -add_rpath @executable_path/../Frameworks \
         "$APP_DIR/Contents/MacOS/SLK_img2pix_cmd" 2>/dev/null || true
   fi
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

if command -v codesign >/dev/null 2>&1 && [ -n "${SLK_CODESIGN_IDENTITY:-}" ]; then
   codesign --force --deep --options runtime --sign "$SLK_CODESIGN_IDENTITY" "$APP_DIR" 2>/dev/null || \
      echo "codesign failed; app remains unsigned." >&2
fi

tar -C "$OUTPUT_DIR/$PKG_NAME" -czf "$OUTPUT_DIR/$PKG_NAME.tar.gz" "SLK_img2pix.app"
echo "UNVERIFIED macOS package: $OUTPUT_DIR/$PKG_NAME.tar.gz"
