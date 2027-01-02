# Bomber

A BomberMan-style game for Windows, written by Fabien Petitgrand between 1998
and 2000. Up to four players share one computer, or play over a network. Any
player can be computer-controlled. The texts of the game are in French or
English.

This repository holds the source code of version 1.0.2.7 and the game data of
version 1.0.2.8, cleaned up so that it builds with current tools.

## Build

You need [CMake](https://cmake.org) 3.20 or later and
[Zig](https://ziglang.org), which provides the C++ compiler, the Windows
headers and the resource compiler. Last built on Linux with CMake 4.5.2 and
Zig 0.18.0-dev.1385.

The first build downloads [SDL3](https://www.libsdl.org) 3.4.22, SDL3_ttf
3.2.2 and [ENet](http://enet.bespin.org) 1.3.18, about 8 MB, and checks them.

```sh
cmake -B build -DCMAKE_TOOLCHAIN_FILE=cmake/zig-x86-windows.cmake
cmake --build build
```

This produces `build/bomber.exe`, a 32-bit Windows program, with `SDL3.dll` and
`SDL3_ttf.dll`, which it needs in its folder.

Run the tests with `tools/test-wine.sh build`, which needs
[Wine](https://www.winehq.org) and `xvfb-run`. On Windows, use
`ctest --test-dir build --output-on-failure`.

### Without the game, on Linux

The rules of the game are in `src/core/`, which needs no Windows. Without
the toolchain file, GCC or Clang builds this library, `src/net/`, `src/platform/`, `src/ui/`
and their tests, but not the game:

```sh
cmake -B build/native
cmake --build build/native
ctest --test-dir build/native --output-on-failure
```

SDL3, SDL3_ttf, FreeType, HarfBuzz and ENet are built from source here (40 MB to download),
with only the parts that are in use. They need no other package.

The address and undefined-behaviour sanitizers are on. `-DSANITIZE=OFF` turns
them off, and `-DCMAKE_CXX_COMPILER=clang++` chooses Clang.

These tests play the acceptance scripts, the reference matches and the reference
pictures too, with the rules and the drawing alone.

## Run

The game looks for its data in the folder that contains the exe, and writes its
settings and scores there. If it may not write there, it uses the `Bomber` folder
in `%APPDATA%` instead. Copy the contents of `data/` next to it:

```sh
cp -r data/. build/
cd build
wine bomber.exe
```

The settings are text that you can edit: `settings.txt` for the last ones, and a
file in `configs/` for each configuration. The binary files of older versions
(`Bomber` and `.cfg`) are not read, nor changed.

In them, a key has the name of its place on a keyboard of the USA. `W` is the
key above `S`, also where that key writes Z. In the options, keys have the names
of your own keyboard.

The texts are in French on a French system, and in English on any other. The
options can choose another language.

To move the game elsewhere, take both DLLs along with `bomber.exe` and the data.

On Windows, start `bomber.exe` directly. This build has only been tested under
Wine so far.

One window shows the menus and the matches. The menus work with the keyboard
(arrows, Tab, Enter, Escape to go back) and with the mouse. After a minute
without a player, the start screen shows a demonstration.

The window can have any size, and Alt+Enter switches to the full screen and
back. Escape ends a match and shows its scores, and the close button ends the
program. The scores of all matches are in the start screen.

The [manual](docs/manual.fr.md) (in French) lists the controls, bonuses,
options and command-line switches. It describes the older version 1.0.2.1: the
switches `-CHECKDX`, `-HEL`, `-HAL`, `-COLOR`, `-FORCECOLOR`, `-ENUMMODES` and
`-RATE`, and the options about DirectDraw and DirectInput, are gone.

### Network play

One player creates a game in the start screen, the others join it with the
address of his computer, for example `192.168.1.2`. They can come during a
match, and play from the next round on. F12 shows the delay of each player.

F1 to F8 send the messages of the options to all. To write one, press 1 (2 for the
second player of a computer), type it, and press Enter. Tab chooses who gets it: all, the own
team, or one player. Meanwhile the match goes on, and nobody at this computer can walk.

Everyone plays with the skin of the host. Who lacks it gets it from him during the match, into
`skins/`. A skin that is there already stays as it is. At most 16 files and 32 MB are
sent. The options can refuse all this.

The game uses the UDP port 31998, or 31999 to 32001 if that one is in use: the
host reads then what the others have to add to his address. To play over the
Internet, his router must pass this port on. Only IPv4 works, and nothing is
encrypted. The [network protocol](docs/protocol.md) tells the rest.

DirectPlay gave way to ENet, and these parts are not back yet: the list of the
games on the local network, watching, and the dedicated server (`-DEDTCP` and
`-DEDIPX` do nothing). When the host leaves, the match ends for all.

This version cannot play with older ones, nor can they with this one.

## Add skins and maps

Each skin is a folder in `data/skins/`, and each map a folder in `data/maps/`.
The game lists them by folder name.

- **Skin:** `sprites.bmp`, 512x512 pixels, laid out like
  [the default one](data/sprites.bmp). It can also hold its own sounds:
  `bonus.wav`, `explosion.wav`, `mort.wav`, `suicide.wav`, `teleport.wav`,
  `vache.wav` and `beep.wav`, each up to 16 MB. The game uses the default file for
  anything missing. Sounds are uncompressed WAV files, 47 seconds at most in CD
  quality. Write file names in lowercase. `sdkskin` is the author's example.
  When `sprites.bmp` cannot be read, the game says so and takes the default one.
- **Map:** `bmap.txt`, 15 lines of 20 characters. `x` is a wall, `1` to `4` are
  the starting positions, and anything else is floor. Spaces count, so keep the
  trailing ones. A line starting with `;` is a comment.
  The game says so when a map is too short or not a text, and takes the default
  one.

## Repository layout

| Path | Contents |
|---|---|
| `src/` | Game code and resources |
| `src/core/` | Rules of the game, for every system |
| `src/net/` | What the programs of a network match tell each other, and how |
| `src/platform/` | What depends on the system |
| `src/ui/` | What the player sees |
| `third_party/miniz/` | [miniz](https://github.com/richgel999/miniz) 3.1.2, compresses files sent to other players |
| `third_party/LiberationSans/` | Licence of the font of the game |
| `third_party/SDL3/`, `third_party/SDL3_ttf/`, `third_party/ENet/` | Licences of what the build downloads |
| `data/` | Logo, default sprites, sounds and map, plus `maps/` and `skins/` |
| `docs/` | Manual, [network protocol](docs/protocol.md) |
| `tests/` | Test programs, run by `ctest` |
| `tests/unit/` | Tests of `src/core/`, `src/net/`, `src/platform/` and `src/ui/` |
| `tests/acceptance/` | [Scripts](tests/acceptance/README.md) that tell what a player sees |
| `tests/reference/` | [Matches and pictures](tests/reference/README.md) that must not change |
| `cmake/` | Zig toolchain file and download of SDL3, SDL3_ttf and ENet |
| `tools/` | Scripts to run the tests and to merge |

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
to the code and data remain with the author. The `winter` skin is by another
author, who set [separate terms](data/skins/winter/read_me.txt).

miniz is under the [MIT licence](third_party/miniz/LICENSE), and so is
[ENet](third_party/ENet/LICENSE).

The font of the game, `data/LiberationSans-Bold.ttf`, comes from the
[Liberation fonts](https://github.com/liberationfonts/liberation-fonts) 2.1.5,
under the [SIL Open Font License 1.1](third_party/LiberationSans/LICENSE).

SDL3 is under the [zlib licence](third_party/SDL3/LICENSE.txt), and so is
[SDL3_ttf](third_party/SDL3_ttf/LICENSE.txt). SDL3_ttf contains
[FreeType](third_party/SDL3_ttf/FreeType.txt),
[HarfBuzz](third_party/SDL3_ttf/HarfBuzz.txt),
[PlutoSVG](third_party/SDL3_ttf/PlutoSVG.txt) and
[PlutoVG](third_party/SDL3_ttf/PlutoVG.txt). Portions of this software are
copyright © 2023 The FreeType Project (https://freetype.org). All rights
reserved.
