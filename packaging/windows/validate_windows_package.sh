#!/bin/sh
set -eu

if [ "$#" -ne 1 ] || [ ! -d "$1" ]; then
   echo "Usage: $0 <extracted-Windows-package-directory>" >&2
   exit 2
fi

PACKAGE_DIR=$1
OBJDUMP=${OBJDUMP:-objdump}
if ! command -v "$OBJDUMP" >/dev/null 2>&1; then
   echo "objdump is required to inspect Windows runtime dependencies." >&2
   exit 1
fi

if [ -z "${WINDOWS_SYSTEM_DIR:-}" ]; then
   if [ -z "${WINDIR:-}" ] || ! command -v cygpath >/dev/null 2>&1; then
      echo "Set WINDOWS_SYSTEM_DIR or run under MSYS2 with WINDIR and cygpath." >&2
      exit 1
   fi
   WINDOWS_SYSTEM_DIR="$(cygpath -u "$WINDIR")/System32"
fi
if [ ! -d "$WINDOWS_SYSTEM_DIR" ]; then
   echo "Windows system DLL directory not found: $WINDOWS_SYSTEM_DIR" >&2
   exit 1
fi

tmp_dir=$(mktemp -d)
cleanup() {
   rm -f "$tmp_dir/images" "$tmp_dir/pe-info" "$tmp_dir/imports"
   rmdir "$tmp_dir"
}
trap cleanup EXIT HUP INT TERM
find "$PACKAGE_DIR" -type f \( -iname '*.exe' -o -iname '*.dll' \) -print > "$tmp_dir/images"
if [ ! -s "$tmp_dir/images" ]; then
   echo "No Windows executables or DLLs found in $PACKAGE_DIR." >&2
   exit 1
fi

failed=0
while IFS= read -r image; do
   if ! "$OBJDUMP" -p "$image" > "$tmp_dir/pe-info"; then
      echo "Could not inspect PE imports: $image" >&2
      failed=1
      continue
   fi
   awk '/DLL Name:/{ print $3 }' "$tmp_dir/pe-info" > "$tmp_dir/imports"
   while IFS= read -r dependency; do
      [ -n "$dependency" ] || continue
      if find "$PACKAGE_DIR" -type f -iname "$dependency" -print -quit | grep . >/dev/null; then
         printf 'Bundled dependency: %s <- %s\n' "$dependency" "$image"
      else
         case "$(printf '%s' "$dependency" | tr '[:upper:]' '[:lower:]')" in
            api-ms-win-*|ext-ms-win-*)
               printf 'Windows API-set dependency: %s <- %s\n' "$dependency" "$image"
               ;;
            *)
               if [ -f "$WINDOWS_SYSTEM_DIR/$dependency" ]; then
                  printf 'Windows system dependency: %s <- %s\n' "$dependency" "$image"
               else
                  echo "Missing non-system runtime dependency: $dependency (imported by $image)" >&2
                  failed=1
               fi
               ;;
         esac
      fi
   done < "$tmp_dir/imports"
done < "$tmp_dir/images"

if [ "$failed" -ne 0 ]; then
   exit 1
fi
echo "All non-system PE runtime dependencies are bundled."
