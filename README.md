# SLK_img2pixel

A tool for transforming images into pixel art, available as a live-preview GUI
(`SLK_img2pix`) and a command-line tool (`SLK_img2pix_cmd`).

# Download

* SLK_img2pixel: [itch.io](https://captain4lk.itch.io/slk-img2pixel)

# Contact

Here is a link to the SLK_img2pixel Discord. Feel free to pop in and make suggestions or ask questions: https://discord.gg/Nch8hjdZ2V

# Documentation

* [MANUAL.md](MANUAL.md) - full usage guide, covers every tab and setting
* [LUA_SCRIPTING.md](LUA_SCRIPTING.md) - scripting reference, for batch conversions and automation
* [docs/BUILDING.md](docs/BUILDING.md) - source builds with the vendored SDL3/SoftLK layout
* [docs/PACKAGING.md](docs/PACKAGING.md) - Linux package creation and unverified Windows/macOS templates
* [docs/PLATFORM_STATUS.md](docs/PLATFORM_STATUS.md) - what has and has not been validated

# Building from source

The repository vendors the SoftLK/HLH sources, Lua 5.4.7, and SDL3 3.4.2
headers/Linux x86_64 library under `third_party/`. On Linux, a C compiler with
OpenMP (`gcc` with `libgomp`) and GNU make are enough for the normal build.

## Linux

```sh
make -j"$(nproc)"
```

This produces `SLK_img2pix` and `SLK_img2pix_cmd` in `../bin` (the default
`BIN_DIR`, matching the original layout; override with
`make BIN_DIR=/path/to/bin`). The binaries link against the vendored SDL3
headers/library; launch with the vendored runtime via:

```sh
./scripts/run_local.sh
# or: LD_LIBRARY_PATH=third_party/sdl3/lib/x86_64-linux-gnu ../bin/SLK_img2pix
```

The legacy Makefile generator has been updated for the vendored layout and is
still usable:

```sh
sh scripts/linux.sh | make -f -
```

Run the C regression tests with `make test`, build the optional color-metric
extension overlay with `make ext`, and run its tests with `make ext-test`.
A CMake build for GUI, CLI, extensions, and tests is also available:

```sh
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake -j"$(nproc)"
ctest --test-dir build/cmake --output-on-failure
```

Create a portable Linux archive and AppImage with bundled SDL3/libgomp wrappers:

```sh
./packaging/linux/package_portable.sh
# writes dist/SLK_img2pix-<version>-linux-<arch>.tar.gz
# and   dist/SLK_img2pix-<version>-linux-<arch>.AppImage
```

The Linux icon `packaging/linux/SLK_img2pix.png` is generated from the existing
macOS icon. If `appimagetool` is missing, the packaging script downloads it to
`/tmp` with `curl`. Running an AppImage directly requires FUSE; without FUSE use
`--appimage-extract-and-run`. The vendored SDL3 runtime and binaries built here
target Ubuntu 26.04/GLIBC 2.43, so rebuild on an older distribution if you
need compatibility with older Linux systems.

## Windows and macOS

GitHub Actions now includes native `windows-latest` (MSYS2 MinGW-w64 with the
SDL3 package) and `macos-latest` (Homebrew SDL3/libomp) build, CTest, and
packaging jobs producing a Windows `.zip` and a macOS `.app` `.zip`. These jobs
use CMake and are **unverified locally** in this Linux environment; see
[docs/BUILDING.md](docs/BUILDING.md),
[docs/PACKAGING.md](docs/PACKAGING.md), and
[docs/PLATFORM_STATUS.md](docs/PLATFORM_STATUS.md) for details and remaining
release gates. `scripts/windows.sh` and `scripts/macos.sh` remain available as
alternative generators.

# Usage

Launch the GUI with `./scripts/run_local.sh` (or the packaged `SLK_img2pix` wrapper).
The command-line tool uses the same conversion engine:

```sh
../bin/SLK_img2pix_cmd --in input.png --out output.png --preset preset.json
../bin/SLK_img2pix_cmd --script convert.lua
```

See [MANUAL.md](MANUAL.md) and [LUA_SCRIPTING.md](LUA_SCRIPTING.md) for the full
option reference.

# Changelog

Current development version: SLK_img2pixel 1.6

----------------------------------------
Version:                SLK_img2pixel 1.6
----------------------------------------

CHANGES:

* new dither modes: bayer 3x3, bayer 5x5, stucki, burkes, sierra, sierra two-row, sierra lite, picocad
* gif import/export (all frames), gui and cmd version
* customizable gui color theme, with default/dark/light/pink presets
* lua scripting support (--script for cmd version, "run script" tool for gui)
* fixed GIF export transparency handling for opaque palette index 0
* normalized palette/image extensions and hardened palette loading
* new settings are stored in the per-user SDL preference directory (existing ./settings.json is still honored)
* removed outdated QOI format advertisement (QOI is not supported)

----------------------------------------
Version:                SLK_img2pixel 1.5 (26.04.2024)
----------------------------------------

CHANGES:

* added new sampling mode --> "cluster"
* combined "ceil", "floor" and "round" sampling options into "nearest"
* added tinting
* optimized and corrected gaussian blur: about 5x faster and more correct for large blurring radius
* sharpening is now unsharp-masking
* new gui
* multithreading
* new color assignment mode: "median-cut"
* new color distance metrics: "weighted rgb" and "redmean"
* removed "yuv", "ycc", "yiq", "hsv" and "xyz" distance metrics

----------------------------------------
Version:                SLK_img2pixel 1.4 (17.09.2022)
----------------------------------------

CHANGES:

* new gui
* drag'n drop support for images
* fixed batch processing appending png extension without removing original extension

----------------------------------------
Version:                SLK_img2pixel 1.3 (21.04.2022)
----------------------------------------

CHANGES:

* fixed multiple memory leaks
* removed supersampling sample mode (virtually the same results can be achieved using a high gauss blurring setting)
* added persistent paths for file/folder selection
* added K-means color distance mode
* made empty tabs in gui unclickable
* removed gif processing (it was basically useless anyway)
* Options in the gui are now only shown if they actually do anything

----------------------------------------
Version:                SLK_img2pixel 1.2 (16.08.2021)
----------------------------------------

CHANGES:

* replaced image quantization algorithm with higher quality one
* added command line version
* added hue adjustment slider
* rearranged the gui, moved all sampling options in separate tab
* added x and y offset sliders for fine-tuned sampling
* added option to add inlines/outlines
* reworked dithering, availible modes: 
   * no dithering
   * bayer 8x8
   * bayer 4x4
   * bayer 2x2
   * cluster 8x8
   * cluster 4x4
   * floyd-steinberg
* lowered memory consumption by using rgb888 pixel format while processing images

----------------------------------------
Version:                SLK_img2pixel 1.1 - color quantization (24.04.2021)
----------------------------------------

CHANGES:

* added support for changing default settings
* fixed kdialog support
* added support for exporting upscaled images
* added color count slider
* added basic color quantization

----------------------------------------
Version:                SLK_img2pixel 1.0 - initial release (14.02.2021)
----------------------------------------

CHANGES:

* improved all sampling modes
* improved gaussian blur and image sharpening
* added color distance calculation modes (CIE76, CIE94, CIEDE2000, XYZ, YCC, YIQ, YUV)

----------------------------------------
Version:                SLK_img2pixel 0.4 - palette formats! (27.01.2021)
----------------------------------------

NOTE: 

* Consider downsizing very high resolution images before using them with SLK_img2pixel. Sharpening and gaussian blur are done on the input image, so performance will suffer when loading high resolution images.

CHANGES:

* fix sharpness not changing at value of 0
* renamed supersampling to box sampling
* added gaussian blur
* added lanczos sample mode
* added support for more palette formats(.gpl,.png,.hex)

----------------------------------------
Version:                SLK_img2pixel 0.3 - supersampling is amazing (24.01.2021)
----------------------------------------

CHANGES:

* preview now drawn by the gpu
* added relative image sizes
* added image sharpening
* improved bilinear sampling
* added bicubic sampling mode
* added supersampling sampling mode (works great for portraits!)

----------------------------------------
Version:                SLK_img2pixel 0.2 - unicode hell (22.01.2021)
----------------------------------------

CHANGES:

* added bilinear sampling mode
* added alpha threshold
* added gif support
* added quake, doom palettes
* added unicode support for windows

----------------------------------------
Version:                SLK_img2pixel 0.1 - initial prerelease (20.01.2021)
----------------------------------------
