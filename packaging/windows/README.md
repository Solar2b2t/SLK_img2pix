# Windows packaging (UNVERIFIED)

Prepared on Linux; neither the cross-build nor a clean Windows launch has been
tested in this environment. Do not treat Windows as a supported release until
built and smoke-tested on a Windows machine.

1. Provide a MinGW-w64/llvm-mingw toolchain and Windows SDL3 headers/import
   libraries/DLLs (the repository only vendors Linux SDL3 binaries).
2. Generate and build with `scripts/windows.sh` (from the repository root):

   ```sh
   MINGW_CC=x86_64-w64-mingw32-gcc MINGW_CXX=x86_64-w64-mingw32-g++
   sh scripts/windows.sh | make -f -
   ```

   The generated makefile outputs `../bin/SLK_img2pix.exe` and
   `../bin/SLK_img2pix_cmd.exe`.
3. Run the packaging template with `SDL3_DLL` pointing at the matching
   `SDL3.dll` and optionally `MINGW_BIN` for runtime DLLs:

   ```sh
   SDL3_DLL=/path/to/SDL3.dll MINGW_BIN=/path/to/mingw/bin \
     sh packaging/windows/package_windows.sh
   ```

The resulting portable directory/archive contains both executables, SDL3 and
available MinGW runtime DLLs, palettes, and license/doc files. Code signing,
installer generation (MSI/Inno Setup), and clean-VM verification are not
implemented.
