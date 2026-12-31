# Platform status

| Platform | Build script | Package template | Status in this environment |
|---|---|---|---|
| Linux x86_64 | `make`, `scripts/linux.sh`, CMake | `packaging/linux/package_portable.sh` (portable `.tar.gz` + `.AppImage`) | Build, tests, CMake, extension build/tests, portable archive, and AppImage validated locally |
| Windows x86_64 | `scripts/windows.sh`, CMake (CI) | `packaging/windows/package_windows.sh` (`.zip`) | Native `windows-latest` CI job configured (MinGW/MSYS2); **UNVERIFIED locally** |
| macOS | `scripts/macos.sh`, CMake (CI) | `packaging/macos/package_macos.sh` (`.app` `.zip`/`.tar.gz`) | Native `macos-latest` CI job configured (Homebrew SDL3/libomp); **UNVERIFIED locally** |
| Linux arm64 | source build only (`scripts/linux.sh`/CMake with matching SDL3) | none | **UNVERIFIED** — vendored SDL3 runtime is x86_64 only |

## Notes

- The vendored SDL3 runtime is Linux x86_64 (`third_party/sdl3/lib/x86_64-linux-gnu`).
  It and binaries built in this environment require GLIBC 2.43 and Ubuntu 26.04
  era runtime libraries (`libFLAC.so.14`, `libpulsecommon-17.0.so`, etc.), so
  the Linux archive is not portable to older distributions without rebuilding.
- The Linux AppImage uses `packaging/linux/SLK_img2pix.png` (converted from the
  macOS `.icns` with Pillow) and downloads `appimagetool` to `/tmp` when absent.
  Direct AppImage execution needs FUSE; use `--appimage-extract-and-run` when
  FUSE is unavailable.
- The optional color-metrics extension uses GNU ld `--wrap=image64_dither` and
  POSIX pthreads, so its binary overlay is enabled only for Linux in CMake.
- Native Windows and macOS binaries/packages are produced by GitHub-hosted CI
  jobs, but have not been run locally in this Linux environment. No clean-VM
  test has been performed for Windows, macOS, Linux arm64, or a minimal Linux
  container without X11/Wayland/audio libraries.
- Personal development files (`settings.json`, `.kilo/`, generated objects) are
  not part of the packaging inputs; the packaging scripts copy only explicit
  release files.
