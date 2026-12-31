# Packaging

## Linux portable archive (verified)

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

and a compressed archive `dist/SLK_img2pix-<version>-linux-<arch>.tar.gz`.
The same script also builds `dist/SLK_img2pix-<version>-linux-<arch>.AppImage`
from an `AppDir` containing the GUI/CLI, bundled SDL3/libgomp, the desktop
entry, palettes, docs, and the Linux icon `packaging/linux/SLK_img2pix.png`
(generated from `resources/macos/icon.icns`). Override values with
`SLK_VERSION`, `SLK_DIST_DIR`, `SLK_BIN_DIR`, or pass `--output DIR`/
`--version VERSION`. `--no-appimage` skips AppImage generation.

`appimagetool` is not a repository dependency. If it is not on `PATH`, the
script downloads the official `appimagetool-<arch>.AppImage` from the AppImage
continuous release into `/tmp` with `curl`. AppImages normally require FUSE to
run directly; on systems without FUSE (or in containers) use
`--appimage-extract-and-run`, for example:

```sh
# extract instead of running directly when FUSE is unavailable
./dist/SLK_img2pix-1.6-linux-x86_64.AppImage --appimage-extract
./squashfs-root/usr/bin/SLK_img2pix_cmd --help
# or run the GUI through the embedded runtime
./dist/SLK_img2pix-1.6-linux-x86_64.AppImage --appimage-extract-and-run
```

The AppImage's default entry point is the GUI; the CLI is available inside the
AppDir at `usr/bin/SLK_img2pix_cmd` after extraction. The portable archive and
AppImage target the Ubuntu 26.04 era (GLIBC 2.43, `libFLAC.so.14`,
`libpulsecommon-17.0.so`, etc.) and do not bundle host X11/Wayland/audio
libraries, so they are not expected to run on older distributions such as
Ubuntu 24.04 without rebuilding.

## Windows ZIP (native CI build; UNVERIFIED locally)

Files: `packaging/windows/package_windows.sh`, `packaging/windows/README.md`.

The CI `windows` job builds natively with MSYS2 MinGW-w64 (`gcc`, `cmake`,
`ninja`, and the `SDL3` package), runs CTest, and invokes the packaging script
with `SDL3_DLL` and `MINGW_BIN` to bundle `SDL3.dll` plus MinGW runtime DLLs
into a portable ZIP. It has not been executed locally in this Linux
environment; treat the Windows artifact as CI-built and unverified until a
clean-VM launch check is done. Code signing and installer generation are not
implemented.

## macOS app ZIP (native CI build; UNVERIFIED locally)

Files: `packaging/macos/package_macos.sh`, `packaging/macos/README.md`.

The CI `macos` job builds natively with Homebrew `sdl3`/`libomp` and CMake,
runs CTest, and packages an `.app` bundle. The script bundles
`libSDL3.dylib`/`libomp.dylib`, rewrites install names to `@rpath`, adds the
Frameworks rpath, ad-hoc signs the bundle unless `SLK_CODESIGN_IDENTITY` is
set, and writes both `.zip` and `.tar.gz`. It has not been executed locally on
macOS; developer ID signing, notarization, universal binaries, and clean-Mac
verification remain open.

## Release gates before public distribution

1. Build and smoke-test each advertised OS/architecture on a clean machine.
2. Verify image open/save, palettes, CLI, Lua scripting, and GUI launch.
3. Bundle or declare every runtime dependency (SDL3, OpenMP, system libs).
4. Re-run the full test suite and extension tests.
5. Review `THIRD_PARTY_NOTICES.md` and include `LICENSE` in every artifact.
6. For Windows/macOS: add signing/notarization and clean-VM checks before
   claiming support.
