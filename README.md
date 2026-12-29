Just Dance 2020 (Wii)
=====================

A work-in-progress matching decompilation of the Wii version of Just Dance 2020.

This repository does **not** contain any game assets or assembly. You need your own copy of the game.

| Version | Region | `main.dol` SHA-1 |
| --- | --- | --- |
| `S2UE41` | USA (En, Fr, Es), Rev 0 | `ea774a551281b86e05d99c6cfa75ea4864787b5a` |

Building
--------

1. Install [Python](https://www.python.org/downloads/) and [ninja](https://github.com/ninja-build/ninja/releases), and add both to `PATH`.
2. Put your disc image (RVZ, ISO or WBFS) in `orig/S2UE41/`.
3. Run:

   ```sh
   python configure.py
   ninja
   ```

The build downloads [decomp-toolkit](https://github.com/encounter/decomp-toolkit) and the compilers it needs. It ends by checking `build/S2UE41/main.dol` against `config/S2UE41/build.sha1`, then prints progress.

Code that has not been decompiled yet is taken from your own copy of the game at build time, so a passing SHA-1 check does not mean the decompilation is finished. The "linked" figure in the progress output is the share that comes from source in `src/`.

Progress and diffing
--------------------

- `python configure.py progress` prints progress from the last build.
- [objdiff](https://github.com/encounter/objdiff) can open this folder as a project to compare functions.

Backups
-------

On Windows, `tools/backup.ps1` saves the source, configuration and git history to `.backups/`, which is never committed.

Credits
-------

The Wii SDK, C library, runtime and MetroTRK sources under `src/revolution`, `src/homebuttonLib`, `src/PowerPC_EABI_Support`, `src/TRK_MINNOW_DOLPHIN` and the matching headers are adapted from [zeldaret/tp](https://github.com/zeldaret/tp), which is released under CC0-1.0. The project layout comes from [dtk-template](https://github.com/encounter/dtk-template), also CC0-1.0.

The HOME Menu in this game is a newer version than the one in zeldaret/tp. `HBMAxSound.cpp` and `HBMCommon.cpp` were written from the code of the game, and `HBMBase.cpp` was changed to match it. Names of functions and variables in these files come from [xbret/xenoblade](https://github.com/xbret/xenoblade) and [doldecomp/ogws](https://github.com/doldecomp/ogws), both CC0-1.0.

`src/revolution/bte` and `include/revolution/bte` are the Bluetooth stack. They are adapted from [Bluedroid](https://android.googlesource.com/platform/external/bluetooth/bluedroid), the later open-source release of the same stack by Broadcom Corporation, under the Apache License 2.0 (see `src/revolution/bte/LICENSE`). The device side of the HID profile comes from the still later [Android Bluetooth stack](https://android.googlesource.com/platform/system/bt), under the same license. Each file has been altered to match the older version in the game. `wbt_ext.c`, `hidd_mgmt.c` and `hidd_pm.c` are not in the public releases and were written from the code of the game. The function names come from zeldaret/tp.

`src/md5` is the public domain [MD5 implementation](http://openwall.info/wiki/people/solar/software/public-domain-source-code/md5) by Alexander Peslyak (Solar Designer), in the form with two versions of the round 3 function. The game compiles it as C++.

`src/zlib` is [zlib](https://zlib.net) 1.2.3 by Jean-loup Gailly and Mark Adler, under the zlib license (see `src/zlib/zlib.h`). `gzio.c`, `uncompr.c`, `zlib.h`, `zutil.c` and `zutil.h` have been altered to match the game, and each says so at the top.

`src/libpng` is [libpng](http://www.libpng.org/pub/png/libpng.html) 1.6.2, unmodified, under the libpng license (see `src/libpng/LICENSE`).

`src/libjpeg` is the decompression part of the Independent JPEG Group's [libjpeg](https://ijg.org) version 6, under the IJG license (see `src/libjpeg/README`, which is unaltered). This software is based in part on the work of the Independent JPEG Group. `jconfig.h` was written for this project, and `jdatasrc.c`, `jddctmgr.c`, `jerror.c`, `jidctred.c`, `jmemnobs.c`, `jpegint.h` and `jutils.c` have been altered to match the game, and each says how at the top. The game compiles these files as C++.

`src/libvpx` is part of [libvpx](https://www.webmproject.org/code/) 1.2.0, the VP8 video library by the WebM Project authors, under a BSD-style license (see `LICENSE`, `PATENTS` and `AUTHORS` in the folder). Only the files the game uses are included. Files altered to match the game say so in their first line. `vpx_config.h`, `vpx_rtcd.h`, `vpx_version.h` and the small headers in `compat` were written for this project, in place of files that the library's own build scripts create.

`src/libwebm` is based on the parser of [libwebm](https://www.webmproject.org/code/), a WebM video file reader by Google and the WebM Project authors, under a BSD-style license (see `LICENSE.TXT`, `PATENTS.TXT` and `AUTHORS.TXT` in the folder). The game uses its own edited copy, split into one file per class, so these files are altered from the 2012 public version and say so at the top.

`src/libvorbis` is [libvorbis](https://xiph.org/vorbis/) 1.3.3 and `src/libogg` is part of [libogg](https://xiph.org/ogg/) 1.3.0, both by the Xiph.Org Foundation, unmodified, under BSD-style licenses (see `COPYING` in each folder). Only the files the game uses are included. `src/libogg/include/ogg/config_types.h` was written for this project.

Placing library code
--------------------

- `tools/find_object.py` finds where the functions of a compiled object sit in the original `main.dol`.
- `tools/place_objects.py` turns that into splits and symbol names, following relocations to find data.
- `tools/link_shift.py` shows which file moves the link when the SHA-1 stops matching.
