#!/bin/sh
set -eu

cd "$(dirname "$0")/.."

CC="${CC:-gcc}"
SOFTLK="third_party/softlk"
CFLAGS="-std=gnu99 -O2 -fopenmp -I. -I$SOFTLK -I$SOFTLK/HLH_gui -I$SOFTLK/3rd -I$SOFTLK/external"
LIBS="-lm -fopenmp"
COLOR="$SOFTLK/shared/color.c"

$CC $CFLAGS tests/test_dither_baseline.c tests/test_support.c dither.c dither_adaptive.c "$COLOR" oklab.c $LIBS -o tests/test_dither_baseline
$CC $CFLAGS tests/test_dither_adaptive.c tests/test_support.c dither.c dither_adaptive.c "$COLOR" oklab.c $LIBS -o tests/test_dither_adaptive
$CC $CFLAGS tests/test_major_features.c tests/test_support.c sample.c kmeans.c dither.c dither_adaptive.c cleanup.c palette_builtin.c slk_limits.c "$COLOR" oklab.c $LIBS -o tests/test_major_features
$CC $CFLAGS tests/test_large_image.c tests/test_support.c sample.c kmeans.c dither.c dither_adaptive.c slk_limits.c "$COLOR" oklab.c $LIBS -o tests/test_large_image
$CC $CFLAGS -Wall -Wextra -I. slk_camera.c tests/test_camera.c $LIBS -o tests/test_camera

./tests/test_dither_baseline
./tests/test_dither_adaptive
./tests/test_major_features
./tests/test_large_image
./tests/test_camera
