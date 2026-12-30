#!/bin/sh
set -eu

cd "$(dirname "$0")/.."

CC="${CC:-gcc}"
CFLAGS="-std=c99 -O2 -I.. -I../HLH -I../HLH_gui -I."
LIBS="-lm -fopenmp"

$CC $CFLAGS tests/test_dither_baseline.c tests/test_support.c dither.o dither_adaptive.o ../shared/color.o $LIBS -o tests/test_dither_baseline
$CC $CFLAGS tests/test_dither_adaptive.c tests/test_support.c dither.o dither_adaptive.o ../shared/color.o $LIBS -o tests/test_dither_adaptive

./tests/test_dither_baseline
./tests/test_dither_adaptive
