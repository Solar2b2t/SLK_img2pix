# Color-distance extension overlay

This directory implements opt-in color-distance metrics without modifying the
base project's source, headers, or makefile.

## Available metrics

- `oklch` — Oklch polar coordinates from the project's Oklab implementation.
- `cielch` — CIELAB LCh polar coordinates (distinct from Oklch).
- `cmc:l:c` — CMC l:c; defaults to `cmc:2:1`.
- `cam16ucs` — stage-4 scaffold; currently reports that it is not enabled.

## Build

```sh
make -C extensions/color_metrics -j4
```

This creates:

```text
../bin/SLK_img2pix_ext
../bin/SLK_img2pix_cmd_ext
```

The base build and its binaries are untouched.

## Run

The stock `SLK_img2pix` binary and its UI radio buttons are intentionally
unchanged; extension metrics are available only in the `_ext` binaries and are
selected through the `SLK_COLOR_METRIC` environment variable.

With no environment variable the extension binary delegates to the original
`image64_dither` implementation:

```sh
LD_LIBRARY_PATH="$HOME/Downloads/slk-img2pixel-win64 (Copy)/softlk-tools/deps/usr/lib/x86_64-linux-gnu" \
  ../bin/SLK_img2pix_ext
```

Select an extension metric:

```sh
SLK_COLOR_METRIC=oklch LD_LIBRARY_PATH="/home/shariq/Downloads/slk-img2pixel-win64 (Copy)/softlk-tools/deps/usr/lib/x86_64-linux-gnu" \
  ../bin/SLK_img2pix_ext
SLK_COLOR_METRIC=cmc:2:1 LD_LIBRARY_PATH="/home/shariq/Downloads/slk-img2pixel-win64 (Copy)/softlk-tools/deps/usr/lib/x86_64-linux-gnu" \
  ../bin/SLK_img2pix_ext
SLK_COLOR_METRIC=cielch LD_LIBRARY_PATH="/home/shariq/Downloads/slk-img2pixel-win64 (Copy)/softlk-tools/deps/usr/lib/x86_64-linux-gnu" \
  ../bin/SLK_img2pix_ext
```

Use `extensions/color_metrics/run_ext.sh` as a convenience wrapper:

```sh
SLK_COLOR_METRIC=oklch ./extensions/color_metrics/run_ext.sh
```

To use the command-line binary:

```sh
SLK_COLOR_METRIC=oklch LD_LIBRARY_PATH="..." ../bin/SLK_img2pix_cmd_ext \
  --in input.png --out output.png --preset preset.json
```

The extension prints `slk_color_metrics: active color metric '...'` to stderr
when a valid metric is selected. Unknown/invalid metrics and `cam16ucs` fall
back to the stock metric after printing an error.

## Tests

```sh
make -C extensions/color_metrics test
```

## Notes

- Existing GUI radio buttons and Lua enums do not expose these metrics
  because the base code is intentionally untouched; selection is external via
  `SLK_COLOR_METRIC`.
- CMC l:c is directional: the palette color is the reference (first argument)
  and the image pixel is the sample (second argument).
- Adaptive flat/edge protection, median-cut and Picocad modes are not
  implemented by the extension engine; they fail explicitly and fall back to
  the stock metric. Diffusion strength and ordered dither amount are honored.
- The extension binary is rebuilt by `make -C extensions/color_metrics`; the
  base binary is not and will never list these metrics in its dropdown.
