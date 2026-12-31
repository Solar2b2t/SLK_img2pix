# Third-Party Notices

SLK_img2pixel is distributed under the CC0 1.0 Universal dedication in
[`LICENSE`](LICENSE), matching the CC0 headers on the original project files.
The following notices are consolidated from the license headers present in the
vendored source tree. They do not replace the original files; keep the
corresponding upstream headers with any redistributed source.

## First-party / SoftLK / HLH files (CC0 1.0)

First-party project files are distributed under the CC0 1.0 dedication in
`LICENSE`. Where project and SoftLK files carry an explicit header, it is the
CC0 dedication below (for example the files listed):

- `include/*.h`, `src/**/*.c`, `src/**/*.h`, `resources/**`
- `third_party/softlk/HLH/**`
- `third_party/softlk/HLH_gui/**` (except third-party headers noted below)
- `third_party/softlk/shared/**`
- `third_party/softlk/external/HLH.h`
- `third_party/softlk/external/HLH_json.h` (project-authored portions)
- `third_party/softlk/external/HLH_qoi.h`
- `third_party/softlk/external/HLH_slk.h`
- `third_party/softlk/external/HLH_stream.h`

Text from those headers:

> To the extent possible under law, the author(s) have dedicated all copyright
> and related and neighboring rights to this software to the public domain
> worldwide. This software is distributed without any warranty.
>
> You should have received a copy of the CC0 Public Domain Dedication along
> with this software. If not, see
> <http://creativecommons.org/publicdomain/zero/1.0/>.

`oklab.c` / `oklab.h` contain a clean Oklab implementation stated to be based
on Björn Ottosson's reference code. The file itself carries no separate
license header; review upstream Oklab licensing before public binary
redistribution.

## SDL3 3.4.2

Files: `third_party/sdl3/` (headers and `lib/x86_64-linux-gnu/libSDL3.so*`).
Source: `third_party/sdl3/include/SDL3/SDL_copying.h`.

```text
Simple DirectMedia Layer
Copyright (C) 1997-2026 Sam Lantinga <slouken@libsdl.org>

This software is provided 'as-is', without any express or implied
warranty.  In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not
   claim that you wrote the original software. If you use this software
   in a product, an acknowledgment in the product documentation would be
   appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be
   misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
```

## Lua 5.4.7

Files: `third_party/softlk/external/lua/`.
Source: copyright notice at the end of `lua.h`.

```text
Copyright (C) 1994-2024 Lua.org, PUC-Rio.

Permission is hereby granted, free of charge, to any person obtaining
a copy of this software and associated documentation files (the
"Software"), to deal in the Software without restriction, including
without limitation the rights to use, copy, modify, merge, publish,
distribute, sublicense, and/or sell copies of the Software, and to
permit persons to whom the Software is furnished to do so, subject to
the following conditions:

The above copyright notice and this permission notice shall be
included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
```

## stb_image v2.28 and stb_image_write v1.16

Files: `third_party/softlk/HLH_gui/stb_image.h`,
`third_party/softlk/HLH_gui/stb_image_write.h`, and
`third_party/softlk/external/stb_image.h`.
Both headers offer a choice of MIT License or Public Domain (Unlicense):

```text
ALTERNATIVE A - MIT License
Copyright (c) 2017 Sean Barrett
Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:
The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

ALTERNATIVE B - Public Domain (www.unlicense.org)
This is free and unencumbered software released into the public domain.
Anyone is free to copy, modify, publish, use, compile, sell, or distribute this
software, either in source code form or as a compiled binary, for any purpose,
commercial or non-commercial, and by any means.
In jurisdictions that recognize copyright laws, the author or authors of this
software dedicate any and all copyright interest in the software to the public
domain. We make this dedication for the benefit of the public at large and to
the detriment of our heirs and successors. We intend this dedication to be an
overt act of relinquishment in perpetuity of all present and future rights to
this software under copyright law.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
```

## cute_files.h, cute_path.h, cute_png.h

Files: `third_party/softlk/external/cute_files.h`,
`third_party/softlk/external/cute_path.h`,
`third_party/softlk/external/cute_png.h` (and duplicate
`third_party/softlk/3rd/cute_files.h`). Each header offers zlib or Public
Domain (Unlicense). Copyright (c) 2017/2019 Randy Gaul
<http://www.randygaul.net>. The zlib alternative is:

```text
This software is provided 'as-is', without any express or implied warranty.
In no event will the authors be held liable for any damages arising from
the use of this software.
Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:
  1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.
  2. Altered source versions must be plainly marked as such, and must not
     be misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.
```

The Public Domain (Unlicense) alternative is the same text reproduced for
stb above.

## rpng v1.5, sdefl and sinfl

File: `third_party/softlk/3rd/rpng.h`. rpng is zlib/libpng licensed, Copyright
(c) 2020-2024 Ramon Santamaria (@raysan5):

```text
This software is provided "as-is", without any express or implied warranty. In no event
will the authors be held liable for any damages arising from the use of this software.

Permission is granted to anyone to use this software for any purpose, including commercial
applications, and to alter it and redistribute it freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not claim that you
  wrote the original software. If you use this software in a product, an acknowledgment
  in the product documentation would be appreciated but is not required.

  2. Altered source versions must be plainly marked as such, and must not be misrepresented
  as being the original software.

  3. This notice may not be removed or altered from any source distribution.
```

The embedded sdefl/sinfl code is dual-licensed MIT or Public Domain
(Unlicense), Copyright (c) 2020 Micha Mettke; the MIT alternative text is:

```text
Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:
The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

The Public Domain alternative is the same text reproduced for stb above.

## tinyfiledialogs v3.9.0

Files: `third_party/softlk/external/tinyfiledialogs.c`,
`third_party/softlk/external/tinyfiledialogs.h`.
Copyright (c) 2014-2021 Guillaume Vareille <http://ysengrin.com>, zlib license:

```text
This software is provided 'as-is', without any express or implied
warranty.  In no event will the authors be held liable for any damages
arising from the use of this software.
Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:
1. The origin of this software must not be misrepresented; you must not
claim that you wrote the original software.  If you use this software
in a product, an acknowledgment in the product documentation would be
appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be
misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
```

## Native File Dialog Extended

Files: `third_party/softlk/external/nfd.h`,
`third_party/softlk/external/nfd_cocoa.m`,
`third_party/softlk/external/nfd_win.cpp`.
The file headers declare "License: Zlib" and authors Bernard Teo and
Michael Labbe. The standard zlib terms are the same as those reproduced for
SDL3/tinyfiledialogs above.

## HLH_json 5/JSON5 parser module

Files: `third_party/softlk/external/HLH_json.h` and
`third_party/softlk/HLH/HLH_json.c` (json5 code by Dominik Madarasz and
r-lyeh):

```text
This software is dual-licensed to the public domain and under the following
license: you are granted a perpetual, irrevocable license to copy, modify,
publish, and distribute this file as you see fit.
No warranty is implied, use at your own risk.
```

## Optparse

Files: `third_party/softlk/external/optparse.h`,
`third_party/softlk/3rd/optparse.h`.

```text
This is free and unencumbered software released into the public domain.
```

## X11 bitmap headers bundled with SDL3

Files: `third_party/sdl3/include/X11/bitmaps/*`. These are SDL3's bundled
build-time bitmap headers. No separate license header is present in those
files; they are covered by the SDL3 distribution in `third_party/sdl3/`.

## GNU libgomp / OpenMP runtime

When built or packaged with OpenMP, the application links against the GNU
OpenMP runtime library (`libgomp.so.1` on Linux, `libgomp-1.dll` on Windows
with MinGW/GCC, or the equivalent runtime from the toolchain). GNU libgomp is
part of GCC, Copyright (C) Free Software Foundation, Inc., and is distributed
under the GNU General Public License version 3 or later together with the GCC
Runtime Library Exception (see the GCC source distribution's `COPYING3` and
`COPYING.RUNTIME` files and https://gcc.gnu.org/onlinedocs/libgomp/). Packages
that bundle the runtime should include the applicable license texts and
corresponding source offer required by those terms.

## GNU libiconv

The Windows UCRT64 package bundles `libiconv-2.dll`, a runtime dependency of
SDL3, and its `libcharset-1.dll` companion.
GNU libiconv is Copyright (C) Free Software Foundation, Inc., with
contributions by Bruno Haible, and is distributed under the GNU Lesser General
Public License, version 2.1 or later. The Windows ZIP includes the license
text from the MSYS2 package as `licenses/libiconv-COPYING.LIB`.
