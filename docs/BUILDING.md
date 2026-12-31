# Building SLK_img2pixel

## Repository layout

- First-party headers live in `include/`, with C sources organized under
  `src/core/`, `src/gui/`, `src/cli/`, and `src/platform/`.
- `third_party/softlk/` vendors SoftLK, HLH, HLH_gui, shared image codecs, and
  Lua 5.4.7.
- `third_party/sdl3/` vendors SDL3 3.4.2 headers and the Linux x86_64 shared
  library (`lib/x86_64-linux-gnu/libSDL3.so*`).
- `tests/` contains the C regression tests and golden fixtures.
- `extensions/color_metrics/` is an optional Linux color-distance overlay that
  uses GNU ld `--wrap=image64_dither`.

## Linux (verified in this environment)

Requirements: a C compiler with OpenMP support (tested with GCC 15 on Ubuntu
26.04), GNU make, and the vendored SDL3 tree. The vendored SDL3 binary targets
GLIBC 2.43/Ubuntu 26.04 runtime libraries; builds on older toolchains need a
matching SDL3 build. CMake 3.16+ is optional for the CMake build.

### Make (developer build)

```sh
make -j"$(nproc)"
```

Outputs `../bin/SLK_img2pix` and `../bin/SLK_img2pix_cmd` by default. Override
the output directory with `make BIN_DIR=/path/to/bin`.

The built binaries need the vendored `libSDL3.so.0` at runtime. Use the helper
or set the library path yourself:

```sh
./scripts/run_local.sh
LD_LIBRARY_PATH="$PWD/third_party/sdl3/lib/x86_64-linux-gnu" ../bin/SLK_img2pix
```

`make run`, `make run-cmd`, and `scripts/run_local.sh` all default to the vendored
SDL3 library directory (`SLK_SDL3_LIBDIR` overrides it).

### Legacy generator scripts

The shell scripts that emit makefiles on stdout were updated from the old
`../shared`/`../HLH` layout to `third_party/`:

```sh
sh scripts/linux.sh | make -f -
```

`scripts/linux.sh` writes objects under `build/linux_generated/` and links with the
vendored SDL3 headers/library. `scripts/macos.sh` and `scripts/windows.sh` follow the same
generated-makefile pattern; see the platform status document.

### Tests

```sh
make test
```

This runs the C regression suite in `tests/build.sh`. The CMake build also
adds `test_mapart`, `test_canvas`, and `test_metrics` (and builds every test
currently present under `tests/`).

Optional extension overlay:

```sh
make ext
make ext-test
```

The extension targets are Linux/GNU-ld specific and are not built on other
platforms.

### CMake build

```sh
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake -j"$(nproc)"
ctest --test-dir build/cmake --output-on-failure
```

The CMake build creates `SLK_img2pix`, `SLK_img2pix_cmd`, and on Linux the
`SLK_img2pix_ext`/`SLK_img2pix_cmd_ext` extension binaries plus test targets.
It uses the vendored SDL3 tree by default; pass
`-DSLK_USE_SYSTEM_SDL3=ON` to use an installed SDL3 package instead. Disable
optional parts with `-DSLK_BUILD_TESTS=OFF` or `-DSLK_BUILD_EXTENSIONS=OFF`.
`cmake --install build/cmake --prefix /some/prefix` installs the GUI/CLI, the
vendored SDL3 runtime on Linux, palettes, docs, and license notices.

## Windows and macOS (unverified)

`scripts/macos.sh`, `scripts/windows.sh`, and the packaging scripts under `packaging/` were
prepared but could not be run on native Windows/macOS hosts here. They require
platform SDL3 binaries/libraries and are not tested. See
[`PLATFORM_STATUS.md`](PLATFORM_STATUS.md) and the packaging READMEs for the
expected steps and remaining release gates.

## Licensing

The root license is CC0 1.0 (`LICENSE`). Consolidated notices for the vendored
SoftLK, SDL3, Lua, stb, rpng, NFD, tinyfiledialogs, and other components are in
[`THIRD_PARTY_NOTICES.md`](../THIRD_PARTY_NOTICES.md).
