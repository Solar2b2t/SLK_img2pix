#!/bin/sh
set -eu

cd "$(dirname "$0")/.."

CC="${CC:-gcc}"
CFLAGS="-std=c99 -O2 -I.. -I../HLH -I../HLH_gui -I."
LIBS="-lm -fopenmp"

$CC $CFLAGS tests/test_dither_baseline.c tests/test_support.c dither.o dither_adaptive.o ../shared/color.o $LIBS -o tests/test_dither_baseline
$CC $CFLAGS tests/test_dither_adaptive.c tests/test_support.c dither.o dither_adaptive.o ../shared/color.o $LIBS -o tests/test_dither_adaptive
$CC $CFLAGS tests/test_major_features.c tests/test_support.c sample.o kmeans.o dither.o dither_adaptive.o cleanup.o palette_builtin.o slk_limits.o ../shared/color.o $LIBS -o tests/test_major_features
$CC $CFLAGS tests/test_large_image.c tests/test_support.c sample.o kmeans.o dither.o dither_adaptive.o slk_limits.o ../shared/color.o $LIBS -o tests/test_large_image
$CC -std=c99 -O2 -Wall -Wextra -I. slk_camera.c tests/test_camera.c -lm -o tests/test_camera

./tests/test_dither_baseline
./tests/test_dither_adaptive
./tests/test_major_features
./tests/test_large_image
./tests/test_camera
