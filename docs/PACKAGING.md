# Packaging

## Linux portable archive (verified locally)

```sh
./packaging/linux/package_portable.sh
# or: make package
```

The script builds the GUI/CLI with the repository Makefile (unless
`--skip-build` is given), then writes:

```text
dist/SLK_img2pix-<version>-linux-<arch>/
  SLK_img2pix                  # launcher wrapper, sets LD_LIBRARY_PATH
  SLK_img2pix_cmd              # CLI launcher wrapper
  bin/SLK_img2pix
  bin/SLK_img2pix_cmd
  lib/libSDL3.so.0             # vendored SDL3 runtime
  lib/libgomp.so.1             # bundled when available from GCC
  share/SLK_img2pixel/palettes/
  share/applications/SLK_img2pix.desktop
  share/doc/SLK_img2pixel/     # docs and licenses
  LICENSE, THIRD_PARTY_NOTICES.md, README.md, MANUAL.md, LUA_SCRIPTING.md
```

The script also builds `dist/SLK_img2pix-<version>-linux-<arch>.tar.gz` and
`dist/SLK_img2pix-<version>-linux-<arch>.AppImage`. The AppImage AppDir contains
the GUI/CLI under `usr/bin`, bundled SDL3/libgomp under `usr/lib`, the desktop
entry, palettes, docs, and the Linux icon `packaging/linux/SLK_img2pix.png`
(generated from `resources/macos/icon.icns`).

Any existing AppImage at the output path is removed before the build is
attempted, so a failed or skipped build cannot leave a stale AppImage behind.
`appimagetool` is not a repository dependency: if it is not on `PATH`, the
script downloads the official `appimagetool-<arch>.AppImage` from the AppImage
continuous release into `/tmp` with `curl`. By default an AppImage failure warns
and keeps the portable archive; set `SLK_REQUIRE_APPIMAGE=1` (or pass
`--require-appimage`) to make missing icon/appimagetool/download/build failures
exit non-zero. `--no-appimage` skips AppImage generation and conflicts with a
required AppImage. Override values with `SLK_VERSION`, `SLK_DIST_DIR`,
`SLK_BIN_DIR`, or pass `--output DIR`/`--version VERSION`.

Local QA verified the TAR.GZ wrapper CLI and AppImage extraction/CLI on Linux
x86_64. AppImages normally require FUSE to run directly; on systems without
FUSE (or in containers) use `--appimage-extract-and-run`, for example:

```sh
# extract instead of running directly when FUSE is unavailable
./dist/SLK_img2pix-1.6-linux-x86_64.AppImage --appimage-extract
LD_LIBRARY_PATH=./squashfs-root/usr/lib ./squashfs-root/usr/bin/SLK_img2pix_cmd --help
# or run the GUI through the embedded runtime
./dist/SLK_img2pix-1.6-linux-x86_64.AppImage --appimage-extract-and-run
```

The AppImage's default entry point is the GUI; the CLI is available inside the
AppDir at `usr/bin/SLK_img2pix_cmd` after extraction. The portable archive and
AppImage target the Ubuntu 26.04 era (GLIBC 2.43, `libFLAC.so.14`,
`libpulsecommon-17.0.so`, etc.) and do not bundle host X11/Wayland/audio
libraries, so they are not expected to run on older distributions such as
Ubuntu 24.04 without rebuilding. The CI Linux job installs the host runtime
libraries required by the vendored `libSDL3.so.0`'s `DT_NEEDED` entries
(`libasound2t64`, `libx11-6`, `libxext6`, `libxcursor1`, `libxi6`,
`libxfixes3`, `libxrandr2`, `libxss1`, `libxtst6`, `libpulse0`, `libfribidi0`,
`libdrm2`, `libgbm1`, `libwayland-egl1`, `libwayland-cursor0`,
`libwayland-client0`, `libxkbcommon0`, and `libdecor-0-0`). Checksums for the
Linux release artifacts are
generated with:

```sh
(cd dist && sha256sum SLK_img2pix-*-linux-*.tar.gz SLK_img2pix-*-linux-*.AppImage > SHA256SUMS)
```

## Windows ZIP (CI-configured; UNVERIFIED locally)

Files: `packaging/windows/package_windows.sh`, `packaging/windows/README.md`.

The CI `windows` job builds natively with MSYS2 UCRT64 (`mingw-w64-ucrt-x86_64-gcc`,
`cmake`, `ninja`, and the `SDL3` package), runs CTest, smoke-tests the built CLI, and
invokes the packaging script with `SDL3_DLL` and `MINGW_BIN` to bundle
`SDL3.dll` plus MinGW runtime DLLs into
`dist/SLK_img2pix-<version>-windows-<arch>.zip` (`*-windows-*.zip` is the CI
artifact path).

The script requires `SDL3_DLL`, `MINGW_BIN`, and `zip` for MinGW builds, and
fails if required runtime DLLs (`libgomp-1.dll`, the matching `libgcc_s_*-1.dll`,
`libstdc++-6.dll`, `libwinpthread-1.dll`) are missing; `SLK_NON_MINGW=1`
explicitly opts out of requiring MinGW DLLs. The old silent `.tar.gz` fallback
was removed. CI installs `zip`/`unzip`, validates the ZIP contents, extracts it,
and runs the packaged `SLK_img2pix_cmd.exe --help`. None of this has been
executed locally in this Linux environment; treat the Windows artifact as
CI-built and unverified until a clean-VM launch check is done. Code signing and
installer generation are not implemented.

## macOS app package (CI-configured; UNVERIFIED locally)

Files: `packaging/macos/package_macos.sh`, `packaging/macos/README.md`.

The CI `macos` job builds natively with Homebrew `sdl3`/`libomp` and CMake,
runs CTest, and packages an `.app` bundle. The script requires both
`libSDL3.dylib` and `libomp.dylib` (from environment or auto-detection), copies
them into `Contents/Frameworks`, rewrites install names to `@rpath` and adds the
`@executable_path/../Frameworks` rpath to the binaries. It fails if
`otool`/`install_name_tool` or `codesign` fails unless explicitly overridden with
`SLK_ALLOW_INSTALL_NAME_FAILURE=1`, `SLK_ALLOW_CODESIGN_FAILURE=1`, or
`SLK_SKIP_CODESIGN=1`. With `SLK_CODESIGN_IDENTITY` it uses Developer ID signing
with hardened runtime/timestamp; otherwise it ad-hoc signs the bundle. It
verifies required bundle paths and writes both `.zip` and `.tar.gz` artifacts.
CI validates the bundle, runs the packaged CLI `--help`, checks the ZIP, and
verifies the signature. It has not been executed locally on macOS; developer ID
signing, notarization, universal binaries, and clean-Mac verification remain
open.

## Release gates before public distribution

1. Build and smoke-test each advertised OS/architecture on a clean machine.
2. Verify image open/save, palettes, CLI, Lua scripting, and GUI launch.
3. Bundle or declare every runtime dependency (SDL3, OpenMP, system libs).
4. Re-run the full test suite and extension tests.
5. Review `THIRD_PARTY_NOTICES.md` and include `LICENSE` in every artifact.
6. For Windows/macOS: add signing/notarization and clean-VM checks before
   claiming support.
7. Publish Linux artifacts with their `SHA256SUMS` and verify the AppImage
   extraction/CLI path in release checks.
