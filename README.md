# SLK_img2pixel

A tool for transforming images into pixel art, available as a live-preview GUI
(`SLK_img2pix`) and a command-line tool (`SLK_img2pix_cmd`).

# Downloads and installation

Prebuilt packages are available on the
[GitHub Releases page](https://github.com/Solar2b2t/SLK_img2pix/releases).
Download the asset matching your operating system from the latest release.

Linux x86_64 is locally verified, including the AppImage. Windows and macOS
packages are built by CI but are not verified locally yet; treat them as
preview builds. The original project is also on
[itch.io](https://captain4lk.itch.io/slk-img2pixel).

## Linux (primary: AppImage)

Download `SLK_img2pix-<version>-linux-x86_64.AppImage`, make it executable, and
run it:

```sh
chmod +x SLK_img2pix-<version>-linux-x86_64.AppImage
./SLK_img2pix-<version>-linux-x86_64.AppImage
```

The AppImage bundles the GUI, the CLI, SDL3, and libgomp. Running it directly
requires FUSE. Without FUSE (for example in containers), use
`--appimage-extract-and-run`, or extract it and run the CLI inside:

```sh
./SLK_img2pix-<version>-linux-x86_64.AppImage --appimage-extract
LD_LIBRARY_PATH=./squashfs-root/usr/lib ./squashfs-root/usr/bin/SLK_img2pix_cmd --help
```

### Linux TAR.GZ alternative

If FUSE is unavailable or you prefer a plain folder, download
`SLK_img2pix-<version>-linux-x86_64.tar.gz`, extract it, and run the launchers
inside the extracted directory:

```sh
tar -xzf SLK_img2pix-<version>-linux-x86_64.tar.gz
./SLK_img2pix-<version>-linux-x86_64/SLK_img2pix
./SLK_img2pix-<version>-linux-x86_64/SLK_img2pix_cmd --help
```

The Linux packages are x86_64 and target Ubuntu 26.04-era runtime libraries
(GLIB 2.43); older distributions may report missing GLIBC versions or libraries
such as `libFLAC.so.14`/`libpulsecommon-17.0.so`. Rebuild from source for older
systems.

## Windows

Download `SLK_img2pix-<version>-windows-x86_64.zip`, extract the whole folder,
and run `SLK_img2pix.exe` or `SLK_img2pix_cmd.exe`. Keep `SDL3.dll` and the
bundled MinGW runtime DLLs, including `libiconv-2.dll`, in the same folder as
the executables. The Windows build is CI-produced and unsigned, so Windows
SmartScreen may show a warning.

## macOS

Download `SLK_img2pix-<version>-macos-<arch>.zip` (a `.tar.gz` is also produced)
and open the extracted `SLK_img2pix.app` bundle. The app bundles SDL3 and
libomp. The macOS build is CI-produced and unverified locally and is not
notarized; if Gatekeeper blocks it, use right-click Open or allow it in System
Settings, or clear the quarantine attribute:

```sh
xattr -dr com.apple.quarantine SLK_img2pix.app
```

## Security and troubleshooting

* Download only from the official [GitHub Releases page](https://github.com/Solar2b2t/SLK_img2pix/releases)
  or the original itch.io page. Release files are not linked individually here.
* Verify the downloaded file against any `SHA256SUMS` published with the
  release (the Linux build produces `dist/SHA256SUMS`).
* Linux: AppImage direct launch needs FUSE; use `--appimage-extract-and-run`
  or the TAR.GZ if FUSE is unavailable. Both Linux packages need the
  Ubuntu 26.04-era runtime libraries noted above.
* Windows/macOS: packages are unsigned (macOS is ad-hoc signed only), so expect
  SmartScreen/Gatekeeper warnings until code signing/notarization is added.
* For CLI problems, run `SLK_img2pix_cmd --help` (use the packaged wrapper on
  Linux) and check the full option reference in [MANUAL.md](MANUAL.md).

# Contact

Here is a link to the SLK_img2pixel Discord. Feel free to pop in and make suggestions or ask questions: https://discord.gg/Nch8hjdZ2V

# Documentation

* [MANUAL.md](MANUAL.md) - full usage guide, covers every tab and setting
* [LUA_SCRIPTING.md](LUA_SCRIPTING.md) - scripting reference, for batch conversions and automation
* [docs/BUILDING.md](docs/BUILDING.md) - source builds with the vendored SDL3/SoftLK layout
* [docs/PACKAGING.md](docs/PACKAGING.md) - Linux packaging, CI package checks, and platform templates
* [docs/PLATFORM_STATUS.md](docs/PLATFORM_STATUS.md) - what has and has not been validated

# Building from source

Detailed build instructions are in [docs/BUILDING.md](docs/BUILDING.md). On
Linux, the repository vendors the SoftLK/HLH sources, Lua 5.4.7, and SDL3
3.4.2 headers/Linux x86_64 library, so GNU make and GCC with OpenMP are enough:

```sh
make -j"$(nproc)"
./scripts/run_local.sh                 # GUI using the vendored SDL3 runtime
make test                              # C regression tests
make ext-test                          # optional Linux extension tests
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake -j"$(nproc)"
ctest --test-dir build/cmake --output-on-failure
```

Produces `../bin/SLK_img2pix` and `../bin/SLK_img2pix_cmd` (override with
`make BIN_DIR=/path/to/bin`; `sh scripts/linux.sh | make -f -` remains an
alternative generator). Build portable Linux packages with:

```sh
./packaging/linux/package_portable.sh
# writes dist/SLK_img2pix-<version>-linux-<arch>.tar.gz
# and   dist/SLK_img2pix-<version>-linux-<arch>.AppImage
```

If `appimagetool` is missing, the packaging script downloads it to `/tmp` with
`curl`; set `SLK_REQUIRE_APPIMAGE=1` to make AppImage creation mandatory. The
vendored SDL3 runtime and binaries built here target Ubuntu 26.04/GLIBC 2.43,
so rebuild on an older distribution if you need compatibility with older
Linux systems.

Windows and macOS native builds are configured in GitHub Actions
(`windows-latest` with MSYS2 MinGW-w64 and `macos-latest` with Homebrew
SDL3/libomp) using CMake; those jobs produce a Windows `.zip` and a macOS
`.app` `.zip`/`.tar.gz` but are **unverified locally** in this Linux
environment. See [docs/BUILDING.md](docs/BUILDING.md),
[docs/PACKAGING.md](docs/PACKAGING.md), and
[docs/PLATFORM_STATUS.md](docs/PLATFORM_STATUS.md) for details and remaining
release gates.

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
