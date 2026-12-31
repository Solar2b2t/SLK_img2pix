# Platform status

| Platform | Build script | Package template | Status in this environment |
|---|---|---|---|
| Linux x86_64 | `make`, `scripts/linux.sh`, CMake | `packaging/linux/package_portable.sh` (portable `.tar.gz`) | Build, tests, CMake, extension build/tests, and portable archive validated locally; AppImage not built (`appimagetool`/icon absent) |
| Windows x86_64 | `scripts/windows.sh` | `packaging/windows/package_windows.sh` | **UNVERIFIED** — no MinGW/SDL3 Windows toolchain or Windows host test performed |
| macOS | `scripts/macos.sh` | `packaging/macos/package_macos.sh` | **UNVERIFIED** — no macOS/SDL3/libomp host test performed |
| Linux arm64 | source build only (`scripts/linux.sh`/CMake with matching SDL3) | none | **UNVERIFIED** — vendored SDL3 runtime is x86_64 only |

## Notes

- The vendored SDL3 runtime is Linux x86_64 (`third_party/sdl3/lib/x86_64-linux-gnu`).
  It and binaries built in this environment require GLIBC 2.43 and Ubuntu 26.04
  era runtime libraries (`libFLAC.so.14`, `libpulsecommon-17.0.so`, etc.), so
  the Linux archive is not portable to older distributions without rebuilding.
- The optional color-metrics extension uses GNU ld `--wrap=image64_dither` and
  POSIX pthreads, so its binary overlay is enabled only for Linux in CMake.
- No clean-VM/clean-machine test has been run for Windows, macOS, Linux arm64,
  or a minimal Linux container without X11/Wayland/audio libraries.
- Personal development files (`settings.json`, `.kilo/`, generated objects) are
  not part of the packaging inputs; the packaging scripts copy only explicit
  release files.
