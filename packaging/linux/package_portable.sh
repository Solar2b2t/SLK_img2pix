#!/bin/sh
# Build a portable Linux x86_64/architecture archive for SLK_img2pixel.
#
# This environment provides tar/zip but not appimagetool/linuxdeploy, so a
# relocatable .tar.gz is the primary verified Linux package. If appimagetool
# and a Linux icon are later added, an AppImage can be produced optionally.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
VERSION="${SLK_VERSION:-1.6}"
ARCH=$(uname -m)
OUTPUT_DIR="${SLK_DIST_DIR:-$ROOT/dist}"
BIN_SRC="${SLK_BIN_DIR:-$ROOT/../bin}"
BUILD=1
MAKE_APPIMAGE=1

while [ "$#" -gt 0 ]; do
   case "$1" in
      --skip-build) BUILD=0 ;;
      --no-appimage) MAKE_APPIMAGE=0 ;;
      --output) shift; OUTPUT_DIR="${1:?missing argument to --output}" ;;
      --version) shift; VERSION="${1:?missing argument to --version}" ;;
      -h|--help)
         printf 'Usage: %s [--skip-build] [--no-appimage] [--output DIR] [--version VERSION]\n' "$0"
         exit 0
         ;;
      *) echo "Unknown option: $1" >&2; exit 2 ;;
   esac
   shift
done

PKG_NAME="SLK_img2pix-${VERSION}-linux-${ARCH}"
PKG_DIR="$OUTPUT_DIR/$PKG_NAME"
rm -rf "$PKG_DIR"
mkdir -p "$PKG_DIR/bin" "$PKG_DIR/lib" "$PKG_DIR/share/SLK_img2pixel/palettes" \
         "$PKG_DIR/share/doc/SLK_img2pixel" "$PKG_DIR/share/applications"

if [ "$BUILD" -eq 1 ]; then
   JOBS=$(nproc 2>/dev/null || echo 2)
   make -C "$ROOT" -j"$JOBS" BIN_DIR="$PKG_DIR/bin"
else
   for bin in SLK_img2pix SLK_img2pix_cmd; do
      if [ ! -x "$BIN_SRC/$bin" ]; then
         echo "Missing $BIN_SRC/$bin; build first or omit --skip-build." >&2
         exit 1
      fi
      cp "$BIN_SRC/$bin" "$PKG_DIR/bin/$bin"
   done
fi

SDL3_SRC=""
for candidate in \
   "$ROOT/third_party/sdl3/lib/$ARCH-linux-gnu/libSDL3.so.0" \
   "$ROOT/third_party/sdl3/lib/x86_64-linux-gnu/libSDL3.so.0" \
   "$ROOT/third_party/sdl3/lib/libSDL3.so.0"; do
   if [ -e "$candidate" ]; then
      SDL3_SRC="$candidate"
      break
   fi
done
if [ -z "$SDL3_SRC" ]; then
   echo "Could not locate vendored libSDL3.so.0 under third_party/sdl3/lib." >&2
   exit 1
fi
cp -L "$SDL3_SRC" "$PKG_DIR/lib/libSDL3.so.0"

GOMP_PATH=$(gcc -print-file-name=libgomp.so.1 2>/dev/null || true)
if [ -n "$GOMP_PATH" ] && [ -f "$GOMP_PATH" ]; then
   cp -L "$GOMP_PATH" "$PKG_DIR/lib/libgomp.so.1"
fi

cat > "$PKG_DIR/SLK_img2pix" <<'LAUNCH'
#!/bin/sh
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
LD_LIBRARY_PATH="$HERE/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export LD_LIBRARY_PATH
exec "$HERE/bin/SLK_img2pix" "$@"
LAUNCH

cat > "$PKG_DIR/SLK_img2pix_cmd" <<'LAUNCH'
#!/bin/sh
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
LD_LIBRARY_PATH="$HERE/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export LD_LIBRARY_PATH
exec "$HERE/bin/SLK_img2pix_cmd" "$@"
LAUNCH

chmod +x "$PKG_DIR/SLK_img2pix" "$PKG_DIR/SLK_img2pix_cmd" \
         "$PKG_DIR/bin/SLK_img2pix" "$PKG_DIR/bin/SLK_img2pix_cmd"

if [ -d "$ROOT/resources/palettes" ]; then
   cp "$ROOT"/resources/palettes/*.gpl "$PKG_DIR/share/SLK_img2pixel/palettes/" 2>/dev/null || true
fi
for doc in README.md MANUAL.md LUA_SCRIPTING.md LICENSE THIRD_PARTY_NOTICES.md; do
   if [ -f "$ROOT/$doc" ]; then
      cp "$ROOT/$doc" "$PKG_DIR/$doc"
      cp "$ROOT/$doc" "$PKG_DIR/share/doc/SLK_img2pixel/$doc"
   fi
done
if [ -d "$ROOT/docs" ]; then
   cp -R "$ROOT/docs/." "$PKG_DIR/share/doc/SLK_img2pixel/"
fi
cp "$ROOT/packaging/linux/SLK_img2pix.desktop" "$PKG_DIR/share/applications/"

TARBALL="$OUTPUT_DIR/$PKG_NAME.tar.gz"
tar -C "$OUTPUT_DIR" -czf "$TARBALL" "$PKG_NAME"

echo "Portable package: $TARBALL"

if [ "$MAKE_APPIMAGE" -eq 1 ]; then
   if command -v appimagetool >/dev/null 2>&1 && [ -f "$ROOT/packaging/linux/SLK_img2pix.png" ]; then
      APPDIR="$OUTPUT_DIR/SLK_img2pix.AppDir"
      rm -rf "$APPDIR"
      mkdir -p "$APPDIR/usr/bin" "$APPDIR/usr/lib" "$APPDIR/usr/share"
      cp "$PKG_DIR/bin/SLK_img2pix" "$PKG_DIR/bin/SLK_img2pix_cmd" "$APPDIR/usr/bin/"
      cp "$PKG_DIR/lib/"* "$APPDIR/usr/lib/"
      cp -R "$PKG_DIR/share/." "$APPDIR/usr/share/"
      cat > "$APPDIR/AppRun" <<'APPRUN'
#!/bin/sh
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
LD_LIBRARY_PATH="$HERE/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export LD_LIBRARY_PATH
exec "$HERE/usr/bin/SLK_img2pix" "$@"
APPRUN
      chmod +x "$APPDIR/AppRun"
      cp "$ROOT/packaging/linux/SLK_img2pix.desktop" "$APPDIR/"
      cp "$ROOT/packaging/linux/SLK_img2pix.png" "$APPDIR/"
      if appimagetool "$APPDIR" "$OUTPUT_DIR/$PKG_NAME.AppImage"; then
         echo "AppImage package: $OUTPUT_DIR/$PKG_NAME.AppImage"
      else
         echo "appimagetool failed; portable archive is still available." >&2
      fi
   else
      echo "appimagetool/Linux icon not available; skipped AppImage (portable archive is usable)."
   fi
fi
