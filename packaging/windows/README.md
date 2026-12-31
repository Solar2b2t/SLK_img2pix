# Windows packaging (UNVERIFIED)

Prepared on Linux; neither the cross-build nor a clean Windows launch has been
tested in this environment. Do not treat Windows as a supported release until
built and smoke-tested on a Windows machine.

1. Provide a MinGW-w64/llvm-mingw toolchain and Windows SDL3 headers/import
   libraries/DLLs (the repository only vendors Linux SDL3 binaries).
2. Generate and build with `scripts/windows.sh` (from the repository root), or
   use the CMake CI job:

   ```sh
   MINGW_CC=x86_64-w64-mingw32-gcc MINGW_CXX=x86_64-w64-mingw32-g++
   sh scripts/windows.sh | make -f -
   ```

   The generated makefile outputs `../bin/SLK_img2pix.exe` and
   `../bin/SLK_img2pix_cmd.exe`.
3. Run the packaging script with `SDL3_DLL`, `MINGW_BIN`, and `zip` available:

   ```sh
   SDL3_DLL=/path/to/SDL3.dll MINGW_BIN=/path/to/mingw/bin \
     sh packaging/windows/package_windows.sh
   ```

For MinGW builds the script requires all runtime DLLs (`libgomp-1.dll`,
`libgcc_s_seh-1.dll` or `libgcc_s_sjlj-1.dll` for i686, `libstdc++-6.dll`,
`libwinpthread-1.dll`) in `MINGW_BIN` and fails if any are missing. For a
non-MinGW toolchain set `SLK_NON_MINGW=1` to opt out. `zip` is required; the
script no longer falls back to `.tar.gz`.

The resulting portable archive `dist/SLK_img2pix-<version>-windows-<arch>.zip`
contains both executables, SDL3 and MinGW runtime DLLs, palettes, and
license/doc files. Code signing, installer generation (MSI/Inno Setup), and
clean-VM verification are not implemented.
