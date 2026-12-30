# References

What the Windows game did in December 2026, before the port to SDL3. The port
must do the same. `bomber_reference` runs the real game with its own clock and
seed, and compares. In the build without Windows, it uses the rules and the
drawing alone.

```sh
ctest --test-dir build -R reference --output-on-failure
```

A test never changes the files here. When it fails, it names the first
difference and writes what the game does now to `build/tests/`, for example
`actual_match_circus.txt` or `actual_fight.png`. `diff` or your eyes show the
rest.

## Matches

Only bots play, so nobody presses keys. The matches are defined in
[referencematch.cpp](../referencematch.cpp).

| File | Bots | Level | Map | Time step | Length | Special |
|---|---|---|---|---|---|---|
| `match_default.txt` | 2 | 3 | default | 20 ms | 60 s | |
| `match_circus.txt` | 3 | 2 | circus | 20 ms | 60 s | |
| `match_oldmap.txt` | 4 | 1 | oldmap | 20 ms | 60 s | |
| `match_four.txt` | 4 | 3 | default | 10 ms | 40 s | Start with 2 bombs and 2 mines |
| `match_teams.txt` | 4 | 2 | default | 20 ms | 60 s | Red 1 and 3, blue 2 and 4 |
| `match_sudden_death.txt` | 4 | 0 | default | 20 ms | 60 s | Sudden death after 20 s |
| `match_uneven_steps.txt` | 4 | 0 | default | 1 to 130 ms | 60 s | |

All bots of a match have the same level: the game has one setting for it. Each
match reaches its third round.

No bot picks up `blow up all bombs` here. The acceptance script
`bonus_blow_up_all_bombs` covers it.

### Format

```
@660
cell 20,5=bomb p3 5 reach 1
p3 kit=bombs 0/1 reach 1 mines 0
p3 y=136.96
```

`@660` is the time in ms. The lines below it are the values that changed since
the step before. All others stayed the same. The first step holds all values,
and the last line is `end`.

| Name | Value |
|---|---|
| `round` | The first is 1 |
| `red points`, `blue points` | |
| `cell C,R` | Column and row from 1. All it holds: `wall`, `crate`, the bonus on the floor or under the crate, bombs with owner, picture of the fuse and reach, `blast` and `burning` crate with owner. `floor` if there is nothing |
| `p1 x`, `p1 y` | In pixels. The middle of the first cell is 16 |
| `p1 look` | Direction and picture of the walk, or `dead` |
| `p1 kit` | Bombs left / most at once, reach, mines, then `long` or `short` fuse, `remote`, `fake`, `reversed` |
| `p1 score` | |

### Positions in a 64-bit build

Positions are 32-bit floats, written with just enough digits to give every bit
back. The comparison is exact, and the build without Windows makes it too: 64-bit
GCC and Clang give the same bits as the 32-bit Windows game. Two things matter
for that:

- `-ffp-contract=off`, or a processor that joins a product and a sum rounds once
  instead of twice.
- A 32-bit x86 build must use SSE2 (`-msse2 -mfpmath=sse`), not the old x87
  unit, which keeps more bits. Zig does so by default.

If a build differs, look for the calculation that rounds differently. A small
tolerance on `x` and `y` alone is not enough: bots decide by position, so one
rounding can change the whole match.

## Pictures

Real pixels, drawn in memory: by the real game under Windows, by the rules and
`src/ui` elsewhere. The comparison is exact and names the first different pixel.
The scenes are defined in [referencepicture.cpp](../referencepicture.cpp).

| File | Scene |
|---|---|
| `board_default.png`, `board_circus.png`, `board_oldmap.png` | Start of a match on each map |
| `fight.png` | `match_four` after 15340 ms: bombs, blasts, burning crates and running players |
| `fight_teams.png` | `match_teams` after 22780 ms: team colours on bombs |
| `sudden_death.png` | `match_sudden_death` after 20080 ms: walls close in |
| `letters.png` | The font of the game: letters, signs, and texts cut at the edges. Drawn by [textpicture.cpp](../textpicture.cpp) |
| `menu.png` | A screen with each part of the menus, in French. The first field is selected. Made by [samplescreen.cpp](../samplescreen.cpp), and first recorded in the build without Windows |
| `score_panel.png` | Panel of four players over the left of the board, without text |
| `skin_default.png` and one for each skin | All its sprites, in the order below |

Rows of a skin picture. The first two are on floor, the others on a plain colour:

1. The 16 floors, the wall, the crate
2. The bonuses, in the order of the [manual](../../docs/manual.fr.md). The
   empty place is a number without bonus
3. The bombs: 12 pictures of the fuse, the remote bomb, the mine before and
   after it is ready
4. The blast (4 pictures), then the burning crate (6)
5. Player 1: 5 steps left, right, up, down
6. Player 2
7. Player 3
8. Player 4
9. The four dead players, then a bomb and a player with the mark of each team

`letters.png` and `menu.png` need the font of the game. The other pictures hold no
text, so that they do not depend on the font:

- The scenes are taken when no message is on the screen.
- The text of the score panel is drawn outside of the picture. Its size depends
  on the font, so the panel has the size that the game uses without a font.

The colours have 32 bits, as in the game. Only (255, 0, 255) is transparent.

The files are PNG, but the test only reads those that it wrote itself. Do not
save them with another program.

A new skin needs a picture: record it.

## Record again

Only when the game must behave differently. This replaces all files:

```sh
cmake --build build --target record_references
```

Commit them alone, and say why they changed. Look at the difference first: it
must hold nothing that you did not expect.
