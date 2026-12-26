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