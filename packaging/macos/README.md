# macOS packaging (UNVERIFIED)

Prepared on Linux; the macOS build script and bundle layout have not been
executed on macOS. Do not treat macOS as a supported release until built,
launched, and tested on a clean macOS machine without Homebrew.

1. On macOS, install SDL3 and libomp (for example via Homebrew), then build:

   ```sh
   sh scripts/macos.sh | make -f -
   ```

   This expects the vendored SoftLK/SDL3 headers under `third_party/` and
   produces `../bin/SLK_img2pix`, `../bin/SLK_img2pix_cmd`, and
   `../bin/SLK_img2pix.app`.
2. Package from prebuilt binaries, optionally bundling dylibs:

   ```sh
   SDL3_DYLIB=/opt/homebrew/lib/libSDL3.dylib \
   LIBOMP_DYLIB=/opt/homebrew/opt/libomp/lib/libomp.dylib \
     sh packaging/macos/package_macos.sh
   ```

Signing, notarization, universal binaries, and clean-machine verification
remain open release tasks.
