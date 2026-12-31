# macOS packaging (UNVERIFIED)

Prepared on Linux; the macOS build script and bundle layout have not been
executed on macOS. Do not treat macOS as a supported release until built,
launched, and tested on a clean macOS machine without Homebrew.

The ARM64 app targets macOS 11.0 (Big Sur). Packaging CI builds SDL3 and
`libomp` from source with a macOS 11.0 deployment target, sets the same CMake
target for the app, and validates that all bundled ARM64 executables target
exactly 11.0 and bundled dylibs do not require a later version. The validator
reports each Mach-O's ARM64 deployment target using `vtool` or `otool`.

1. On macOS, install SDL3 and libomp (for example via Homebrew), then build:

   ```sh
   sh scripts/macos.sh | make -f -
   ```

   This expects the vendored SoftLK/SDL3 headers under `third_party/` and
   produces `../bin/SLK_img2pix`, `../bin/SLK_img2pix_cmd`, and
   `../bin/SLK_img2pix.app`.
2. Package from prebuilt binaries, providing the matching dylibs:

   ```sh
   SDL3_DYLIB=/opt/homebrew/lib/libSDL3.dylib \
   LIBOMP_DYLIB=/opt/homebrew/opt/libomp/lib/libomp.dylib \
     sh packaging/macos/package_macos.sh
   ```

The script requires both `libSDL3.dylib` and `libomp.dylib`, verifies the bundle
paths, and fails if `otool`/`install_name_tool` or `codesign` fails unless you
explicitly pass `SLK_ALLOW_INSTALL_NAME_FAILURE=1`, `SLK_ALLOW_CODESIGN_FAILURE=1`,
or `SLK_SKIP_CODESIGN=1`. Signing, notarization, universal binaries, and
clean-machine verification remain open release tasks.
