# Platform status

| Platform | Build script | Package template | Status in this environment |
|---|---|---|---|
| Linux x86_64 | `make`, `scripts/linux.sh`, CMake | `packaging/linux/package_portable.sh` (portable `.tar.gz` + `.AppImage`) | **Verified locally:** Make/CMake builds, CTest, Make tests, extension build/tests, TAR.GZ contents and wrapper CLI, AppImage extraction and extracted CLI, SHA256SUMS |
| Windows x86_64 | `scripts/windows.sh`, CMake (CI) | `packaging/windows/package_windows.sh` (`.zip`) | Native `windows-latest` CI job configured (MinGW/MSYS2, ZIP validation, packaged CLI smoke test); **UNVERIFIED locally** |
| macOS | `scripts/macos.sh`, CMake (CI) | `packaging/macos/package_macos.sh` (`.app` `.zip`/`.tar.gz`) | Native `macos-latest` CI job configured (Homebrew SDL3/libomp, bundle/codesign/ZIP/CLI checks); **UNVERIFIED locally** |
| Linux arm64 | source build only (`scripts/linux.sh`/CMake with matching SDL3) | none | **UNVERIFIED** — vendored SDL3 runtime is x86_64 only |

## Notes

- Linux x86_64 is the only platform verified locally. Local verification covered
  the Make and CMake builds, CTest, `make test`, extension build/tests, the
  Linux TAR.GZ, AppImage extraction/CLI, and `dist/SHA256SUMS`. Direct AppImage
  execution via FUSE and a clean-VM GUI launch were not verified; AppImage
  extraction (`--appimage-extract`) and the extracted CLI were. The AppImage is
  removed before each packaging attempt, and `SLK_REQUIRE_APPIMAGE=1` makes
  missing-AppImage failures fatal.
- The vendored SDL3 runtime is Linux x86_64 (`third_party/sdl3/lib/x86_64-linux-gnu`).
  It and binaries built in this environment require GLIBC 2.43 and Ubuntu 26.04
  era runtime libraries (`libFLAC.so.14`, `libpulsecommon-17.0.so`, etc.), so
  the Linux archive is not portable to older distributions without rebuilding.
- The Linux AppImage uses `packaging/linux/SLK_img2pix.png` (converted from the
  macOS `.icns` with Pillow) and downloads `appimagetool` to `/tmp` when absent.
  Direct AppImage execution needs FUSE; use `--appimage-extract-and-run` when
  FUSE is unavailable. The CLI is inside the AppDir at `usr/bin/SLK_img2pix_cmd`.
- The optional color-metrics extension uses GNU ld `--wrap=image64_dither` and
  POSIX pthreads, so its binary overlay is enabled only for Linux in CMake.
- Windows and macOS CI jobs are configured (including package validation and
  packaged-CLI smoke tests), but their native binaries and packages have not
  been built or run locally in this Linux environment. Windows packaging now
  requires `zip` and the MinGW runtime DLLs (unless `SLK_NON_MINGW=1`); macOS
  packaging requires SDL3/libomp dylibs and fails on install_name_tool/codesign
  failures unless explicitly overridden. No clean-VM test has been performed for
  Windows, macOS, Linux arm64, or a minimal Linux container without
  X11/Wayland/audio libraries.
- Personal development files (`settings.json`, `.kilo/`, generated objects) are
  not part of the packaging inputs; the packaging scripts copy only explicit
  release files. The vendored OpenMP pragma in `third_party/softlk/shared/image.c`
  is preserved as-is.
