# References

What the Windows game did in December 2026, before the port to SDL3. The port
must do the same. `bomber_reference` runs the real game with its own clock and
seed, and compares.

```sh
ctest --test-dir build -R reference --output-on-failure
```

A test never changes the files here. When it fails, it names the first
difference and writes what the game does now to
`build/tests/actual_match_circus.txt`. `diff` shows the rest.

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
back. The comparison is exact: today's debug and release builds agree. A 64-bit
build, or another compiler, may round differently. If it does, first look for
the calculation that differs. A small tolerance on `x` and `y` alone will not
be enough: bots decide by position, so one rounding can change the whole match.

## Record again

Only when the game must behave differently. This replaces all files:

```sh
cmake --build build --target record_references
```

Commit them alone, and say why they changed. Look at the difference first: it
must hold nothing that you did not expect.
