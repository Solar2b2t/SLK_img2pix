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
Override values with `SLK_VERSION`, `SLK_DIST_DIR`, `SLK_BIN_DIR`, or pass
`--output DIR`/`--version VERSION`. `--no-appimage` skips the optional
AppImage check.

AppImage output is prepared conditionally, but this environment does not
provide `appimagetool` or a Linux icon, so no AppImage was produced or tested.
The portable archive is the delivered Linux package. System X11/Wayland/audio
libraries are still expected from the host distribution (the vendored
`libSDL3.so.0` lists them as dependencies); the package does not bundle those
transitive system libraries. The vendored SDL3 binary and the binaries built
here target the Ubuntu 26.04 era (GLIBC 2.43, `libFLAC.so.14`,
`libpulsecommon-17.0.so`, etc.), so this archive is not expected to run on
older distributions such as Ubuntu 24.04; rebuild on an older toolchain for
that target.

## Windows template (UNVERIFIED)

Files: `packaging/windows/package_windows.sh`, `packaging/windows/README.md`.

Expects prebuilt Windows executables plus `SDL3_DLL` and optional MinGW runtime
DLLs. It stages a portable directory and ZIP. It has not been executed with a
Windows toolchain or on Windows; code signing/installer generation is not
implemented.

## macOS template (UNVERIFIED)

Files: `packaging/macos/package_macos.sh`, `packaging/macos/README.md`.

Expects a macOS build and optionally `SDL3_DYLIB`/`LIBOMP_DYLIB`. It stages a
`.app` bundle with a launcher wrapper and creates a `.tar.gz`. It has not been
executed on macOS; signing, notarization, universal binaries, and clean-Mac
verification remain open.

## Release gates before public distribution

1. Build and smoke-test each advertised OS/architecture on a clean machine.
2. Verify image open/save, palettes, CLI, Lua scripting, and GUI launch.
3. Bundle or declare every runtime dependency (SDL3, OpenMP, system libs).
4. Re-run the full test suite and extension tests.
5. Review `THIRD_PARTY_NOTICES.md` and include `LICENSE` in every artifact.
6. For Windows/macOS: add signing/notarization and clean-VM checks before
   claiming support.
