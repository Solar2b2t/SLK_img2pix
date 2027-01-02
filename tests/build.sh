#!/bin/sh
set -eu

cd "$(dirname "$0")/.."

CC="${CC:-gcc}"
SOFTLK="third_party/softlk"
CFLAGS="-std=gnu99 -O2 -fopenmp -Iinclude -I. -I$SOFTLK -I$SOFTLK/HLH_gui -I$SOFTLK/3rd -I$SOFTLK/external -I$SOFTLK/../sdl3/include"
LIBS="-lm -fopenmp"
COLOR="$SOFTLK/shared/color.c"

$CC $CFLAGS tests/test_dither_baseline.c tests/test_support.c src/core/dither.c src/core/dither_adaptive.c "$COLOR" src/core/oklab.c $LIBS -o tests/test_dither_baseline
$CC $CFLAGS tests/test_dither_adaptive.c tests/test_support.c src/core/dither.c src/core/dither_adaptive.c "$COLOR" src/core/oklab.c $LIBS -o tests/test_dither_adaptive
$CC $CFLAGS tests/test_major_features.c tests/test_support.c src/core/sample.c src/core/kmeans.c src/core/dither.c src/core/dither_adaptive.c src/core/cleanup.c src/core/palette_builtin.c src/core/slk_limits.c "$COLOR" src/core/oklab.c $LIBS -o tests/test_major_features
$CC $CFLAGS tests/test_large_image.c tests/test_support.c src/core/sample.c src/core/kmeans.c src/core/dither.c src/core/dither_adaptive.c src/core/slk_limits.c "$COLOR" src/core/oklab.c $LIBS -o tests/test_large_image
$CC $CFLAGS -Wall -Wextra -Iinclude -I. src/gui/slk_camera.c tests/test_camera.c $LIBS -o tests/test_camera
$CC $CFLAGS tests/test_reliability.c tests/test_support.c src/core/hscb.c src/core/sharp.c src/core/blur.c src/core/gamma.c src/core/palette.c "$SOFTLK/HLH/HLH_base_all.c" "$SOFTLK/shared/png.c" "$SOFTLK/shared/gif.c" "$SOFTLK/shared/gif_read.c" "$COLOR" $LIBS -o tests/test_reliability

./tests/test_dither_baseline
./tests/test_dither_adaptive
./tests/test_major_features
./tests/test_large_image
./tests/test_camera
./tests/test_reliability
