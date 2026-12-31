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

## Windows (native CI job; unverified locally)

The GitHub Actions workflow builds natively on `windows-latest` with MSYS2
UCRT64 (`mingw-w64-ucrt-x86_64-gcc`, `cmake`, `ninja`, and the MSYS2 `SDL3`
package). The CI job configures with `-DSLK_USE_SYSTEM_SDL3=ON
-DSLK_BUILD_EXTENSIONS=OFF`, builds the GUI and CLI, runs CTest, smoke-tests the
CLI, and creates a portable ZIP via `packaging/windows/package_windows.sh`.

```sh
cmake -S . -B build/cmake -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$MINGW_PREFIX" \
  -DSLK_USE_SYSTEM_SDL3=ON -DSLK_BUILD_EXTENSIONS=OFF
cmake --build build/cmake
ctest --test-dir build/cmake --output-on-failure
SDL3_DLL="$MINGW_PREFIX/bin/SDL3.dll" MINGW_BIN="$MINGW_PREFIX/bin" \
  sh packaging/windows/package_windows.sh
```

On Windows, CMake marks the GUI as a Windows-subsystem executable and links
`SDL3::SDL3main`; CMake runtime outputs go to `../bin` for packaging discovery.
The `scripts/windows.sh` generator remains an alternative unverified path.
**These native Windows builds and packages are unverified locally.**

## macOS (native CI job; unverified locally)

The GitHub Actions workflow builds natively on `macos-latest` with Homebrew
`SDL3`, `libomp`, `cmake`, and `ninja`, runs CTest, and packages a signed-ad-hoc
`.app` bundle with bundled `libSDL3.dylib`/`libomp.dylib` and rewritten install
names.

```sh
brew install sdl3 libomp cmake ninja
SDL3_PREFIX="$(brew --prefix sdl3)"
OMP_PREFIX="$(brew --prefix libomp)"
cmake -S . -B build/cmake -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$SDL3_PREFIX;$OMP_PREFIX" \
  -DSLK_USE_SYSTEM_SDL3=ON -DSLK_BUILD_EXTENSIONS=OFF \
  -DOpenMP_C_FLAGS="-Xpreprocessor -fopenmp -I$OMP_PREFIX/include" \
  -DOpenMP_C_LIB_NAMES=omp \
  -DOpenMP_omp_LIBRARY="$OMP_PREFIX/lib/libomp.dylib"
cmake --build build/cmake
ctest --test-dir build/cmake --output-on-failure
SDL3_DYLIB="$SDL3_PREFIX/lib/libSDL3.dylib" \
LIBOMP_DYLIB="$OMP_PREFIX/lib/libomp.dylib" \
  sh packaging/macos/package_macos.sh
```

CMake runtime outputs go to `../bin` so the macOS packaging script can find
them. `scripts/macos.sh` remains an alternative unverified path.
**These native macOS builds and packages are unverified locally.**

## Licensing

The root license is CC0 1.0 (`LICENSE`). Consolidated notices for the vendored
SoftLK, SDL3, Lua, stb, rpng, NFD, tinyfiledialogs, and other components are in
[`THIRD_PARTY_NOTICES.md`](../THIRD_PARTY_NOTICES.md).
