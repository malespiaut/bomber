# Bomber

A BomberMan-style game for Windows, written by Fabien Petitgrand between 1998
and 2000. Up to four players share one computer, or play over a network with
DirectPlay. Any player can be computer-controlled. The interface is in French.

This repository holds the source code of version 1.0.2.7 and the game data of
version 1.0.2.8, cleaned up so that it builds with current tools.

## Build

You need [CMake](https://cmake.org) 3.20 or later and
[Zig](https://ziglang.org), which provides the C++ compiler, the Windows
headers and the resource compiler. Last built on Linux with CMake 4.5.2 and
Zig 0.18.0-dev.1385.

```sh
cmake -B build -DCMAKE_TOOLCHAIN_FILE=cmake/zig-x86-windows.cmake
cmake --build build
```

This produces `build/bomber.exe`, a 32-bit Windows program.

Run the tests with `ctest --test-dir build --output-on-failure`. On other
systems than Windows, this needs [Wine](https://www.winehq.org).

## Run

The game looks for its data in the folder that contains the exe, and writes its
settings and scores there. Copy the contents of `data/` next to it:

```sh
cp -r data/. build/
cd build
wine bomber.exe
```

On Windows, start `bomber.exe` directly. This build has only been tested under
Wine so far.

The [manual](docs/manual.fr.md) (in French) lists the controls, bonuses,
options and command-line switches. It describes the older version 1.0.2.1.

### Network play

This version cannot join games hosted by the original releases (1.0.2.8 and
older), nor the reverse: the file-transfer format changed, and so did the
identifier that DirectPlay uses to find games.

## Add skins and maps

Each skin is a folder in `data/skins/`, and each map a folder in `data/maps/`.
The game lists them by folder name.

- **Skin:** `sprites.bmp`, 512x512 pixels, laid out like
  [the default one](data/sprites.bmp). It can also hold its own sounds:
  `bomber.wav`, `bonus.wav`, `explosion.wav`, `mort.wav`, `suicide.wav`,
  `teleport.wav`, `vache.wav` and `beep.wav`. The game uses the default file for
  anything missing. Without `teleport.wav`, however, it ignores all of the
  skin's sounds except `bomber.wav`. `sdkskin` is the author's example.
- **Map:** `bmap.txt`, 15 lines of 20 characters. `x` is a wall, `1` to `4` are
  the starting positions, and anything else is floor. Spaces count, so keep the
  trailing ones. A line starting with `;` is a comment.

## Repository layout

| Path | Contents |
|---|---|
| `src/` | Game code and resources; `src/cson/` is the voice chat codec |
| `third_party/miniz/` | [miniz](https://github.com/richgel999/miniz) 3.1.2, compresses files sent to other players |
| `third_party/fft4asm/` | Phil Karn's FFT (1995), in the version adapted for the voice codec |
| `data/` | Default sprites, sounds and map, plus `maps/` and `skins/` |
| `docs/` | Manual |
| `tests/` | Test programs, run by `ctest` |
| `cmake/` | Zig toolchain file |

## Original release

The original 1.0.2.8 program is still in the Git history:

```sh
git show ed8198b:data/Bomber.exe > Bomber.exe
```

It also needs the original data, which is in the same commit.

Contact details from the original `LisezMoi.txt`, kept for the record. They date
from 2000 and have not been checked:

- Updates and new skins: `http://perso.club-internet.fr/fabienpg`
- Fabien Petitgrand: `petitgrf@esiee.fr`

## Licence

The author supplied no licence with the game, so none is given here: all rights
to the code and data remain with the author. The files in `third_party/fft4asm/` state
no licence either. The `winter` skin is by another author, who
set [separate terms](data/skins/winter/read_me.txt).

miniz is under the [MIT licence](third_party/miniz/LICENSE).
