#!/bin/sh
set -eu

if [ "$#" -ne 1 ]; then
   echo "Usage: $0 /path/to/SLK_img2pix.app" >&2
   exit 2
fi

APP_DIR=$1
CONTENTS="$APP_DIR/Contents"
PLIST="$CONTENTS/Info.plist"
MINIMUM_VERSION=11.0

for required in \
   "$PLIST" \
   "$CONTENTS/MacOS/SLK_img2pix" \
   "$CONTENTS/MacOS/SLK_img2pix.bin" \
   "$CONTENTS/MacOS/SLK_img2pix_cmd" \
   "$CONTENTS/Frameworks/libSDL3.dylib" \
   "$CONTENTS/Frameworks/libomp.dylib" \
   "$CONTENTS/Resources/SLK_img2pix.icns" \
   "$CONTENTS/Resources/palettes"; do
   if [ ! -e "$required" ]; then
      echo "macOS bundle is missing required path: $required" >&2
      exit 1
   fi
done

if [ ! -x "$CONTENTS/MacOS/SLK_img2pix" ] ||
   [ ! -x "$CONTENTS/MacOS/SLK_img2pix.bin" ] ||
   [ ! -x "$CONTENTS/MacOS/SLK_img2pix_cmd" ]; then
   echo "macOS bundle contains a non-executable application binary." >&2
   exit 1
fi

if ! command -v lipo >/dev/null 2>&1 ||
   { ! command -v vtool >/dev/null 2>&1 && ! command -v otool >/dev/null 2>&1; }; then
   echo "lipo and either vtool or otool are required to validate Mach-O targets." >&2
   exit 1
fi

plist_minimum=$(/usr/libexec/PlistBuddy -c 'Print :LSMinimumSystemVersion' "$PLIST")
if [ "$plist_minimum" != "$MINIMUM_VERSION" ]; then
   echo "LSMinimumSystemVersion is $plist_minimum; expected $MINIMUM_VERSION." >&2
   exit 1
fi

version_is_at_most()
{
   awk -v actual="$1" -v limit="$2" 'BEGIN {
      split(actual, a, ".")
      split(limit, l, ".")
      for (i = 1; i <= 3; i++) {
         av = a[i] + 0
         lv = l[i] + 0
         if (av < lv) exit 0
         if (av > lv) exit 1
      }
      exit 0
   }'
}

deployment_target()
{
   target_file=$1
   version=""
   if command -v vtool >/dev/null 2>&1; then
      version=$(vtool -arch arm64 -show-build "$target_file" 2>/dev/null |
         awk '$1 == "minos" { print $2; exit }' || true)
   fi
   if [ -z "$version" ] && command -v otool >/dev/null 2>&1; then
      version=$(otool -arch arm64 -l "$target_file" 2>/dev/null | awk '
         /cmd LC_BUILD_VERSION/ { build = 1; legacy = 0; next }
         /cmd LC_VERSION_MIN_MACOSX/ { legacy = 1; build = 0; next }
         /cmd LC_/ { build = 0; legacy = 0 }
         build && $1 == "minos" { print $2; exit }
         legacy && $1 == "version" { print $2; exit }
      ' || true)
   fi
   if [ -z "$version" ]; then
      echo "Could not read the ARM64 macOS deployment target from $target_file." >&2
      return 1
   fi
   printf '%s\n' "$version"
}

validate_macho()
{
   target_file=$1
   kind=$2
   architectures=$(lipo -archs "$target_file" 2>/dev/null) || {
      echo "Could not inspect architectures in $target_file." >&2
      return 1
   }
   case " $architectures " in
      *" arm64 "*) ;;
      *)
         echo "$target_file does not contain an ARM64 slice ($architectures)." >&2
         return 1
         ;;
   esac

   target_version=$(deployment_target "$target_file") || return 1
   printf '%s: ARM64 minimum macOS %s\n' "$target_file" "$target_version"
   if [ "$kind" = executable ]; then
      if [ "$target_version" != "$MINIMUM_VERSION" ]; then
         echo "$target_file targets macOS $target_version; expected exactly $MINIMUM_VERSION." >&2
         return 1
      fi
   elif ! version_is_at_most "$target_version" "$MINIMUM_VERSION"; then
      echo "$target_file requires macOS $target_version, later than the declared $MINIMUM_VERSION." >&2
      return 1
   fi
}

for executable in \
   "$CONTENTS/MacOS/SLK_img2pix.bin" \
   "$CONTENTS/MacOS/SLK_img2pix_cmd"; do
   validate_macho "$executable" executable
done

find "$CONTENTS/MacOS" "$CONTENTS/Frameworks" -type f -print |
{
   validation_failed=0
   while IFS= read -r candidate; do
      case "$candidate" in
         "$CONTENTS/MacOS/SLK_img2pix.bin"|"$CONTENTS/MacOS/SLK_img2pix_cmd")
            continue
            ;;
      esac
      if file "$candidate" | grep -q 'Mach-O'; then
         case "$candidate" in
            "$CONTENTS/MacOS"/*) kind=executable ;;
            *) kind=dependency ;;
         esac
         if ! validate_macho "$candidate" "$kind"; then
            validation_failed=1
         fi
      fi
   done
   [ "$validation_failed" -eq 0 ]
}
