# Acceptance scripts

Each `.txt` file here is one test: a small match, told in the words of a
player. `bomber_accept` plays it with the real game, without a window. It gives
the time, the chance and the keys itself, so a script always gives the same
result. In the build without Windows, it plays it with the rules alone.

```
# A kill gives three points
given 2 players
and the board has no crates
and player 1 starts at column 3, row 1
and player 2 starts at column 4, row 1
when player 1 presses the bomb key
and player 1 walks left 2 cells
and player 1 walks down 2 cells
and 3500 ms pass
then player 2 is dead
and player 1 has 3 points
```

## Rules

- One sentence per line. The first word is `given` (before the match), `when`
  (what happens) or `then` (what must be true). `and` repeats the word before.
- `given` comes first. `when` and `then` can alternate. The last line is a
  `then`.
- `#` starts a comment.
- Columns go from 1 to 20 and rows from 1 to 15, from the top left corner.
- Times are in milliseconds of the game (`ms`), not of the clock on the wall.
- The script stops at the first false `then`, and shows what is really there.

What is not `given` is as in a new game: 2 players, seed 1, the default map with
its crates, no teams, no sudden death.

## Sentences

`N` is a number, `P` a player from 1 to 4, `C` a column, `R` a row.

### given

| Sentence | Meaning |
|---|---|
| `N players` | 2 to 4 |
| `seed N` | Another number gives other crates, bonuses and luck |
| `map NAME` | A folder of `data/maps/` |
| `the board has no crates` | Only walls and floor |
| `column C, row R holds a wall` | Also `a crate` |
| `column C, row R holds the bonus BONUS` | It lies on the floor |
| `column C, row R holds a crate that hides the bonus BONUS` | |
| `player P starts at column C, row R` | Else on the place that the map gives |
| `player P is in the red team` | Also `blue`. Without a team, a player is alone |
| `every player starts with N bombs` | Also `N mines` and `a reach of N`. The reach is at least 1 |
| `sudden death after N ms` | 0 for never |
| `the bonus normal fuse also ends reversed keys` | A rule of the game, off in a new game |

Places on the board are for the first round only. The rules stay.

### when

| Sentence | Meaning |
|---|---|
| `N ms pass` | |
| `player P walks right N cells` | Also `left`, `up`, `down`. Holds the key until the middle of that cell. One cell takes about 110 ms. The script is broken if the way is blocked |
| `player P presses the KEY key` | Short: 50 ms |
| `player P holds the KEY key` | Until he releases it |
| `player P releases the KEY key` | |

`KEY` is `up`, `down`, `left`, `right`, `bomb`, `detonator` or `fake bomb`.

### then

| Sentence | Meaning |
|---|---|
| `column C, row R holds THING` | `a wall`, `a crate`, `a bomb`, `a mine`, `a blast`, `the bonus BONUS` or `nothing`. A cell can hold several. A fake bomb looks like a bomb, and a crate hides its bonus |
| `column C, row R does not hold THING` | |
| `the board has N crates` | Also `no crates` |
| `player P is at column C, row R` | Also `is not at` |
| `player P is alive` | Also `dead` |
| `player P has N points` | Also `kills` and `suicides` |
| `the red team has N points` | Also `blue` |
| `round N is being played` | The first is 1 |

### Bonuses

In the order of the [manual](../../docs/manual.fr.md): `longer blast`,
`one more bomb`, `longest blast`, `short fuse`, `normal fuse`, `long fuse`,
`fake bombs`, `remote bombs`, `nuclear blast`, `blow up all bombs`, `teleport`,
`one more mine`, `reversed keys`.

## Add a script

Put the file here and build again: CMake finds it, and the test is called
`accept.` and the name of the file. To run one:

```sh
ctest --test-dir build -R accept.death_other_bomb --output-on-failure
```

**The function does not exist yet:** add the name to `NOT_DELIVERED` in
[tests/CMakeLists.txt](../CMakeLists.txt). `ctest -L not_delivered` lists these
scripts. The commit that delivers the function takes the name out.

| Result | Normal script | Not delivered |
|---|---|---|
| All true | passes | **fails**: take the mark away |
| A `then` is false | fails | passes |
| An unknown sentence | fails, and names it | passes |
| Broken: no file, impossible number, blocked way, crash | fails | **fails** |

This is not the `WILL_FAIL` of CTest: that one would also accept a crash.

**A new sentence:** add it to `AllSentences` in
[bomber_accept.cpp](../bomber_accept.cpp) and to this page. Use words that a
player understands, never those of the code or of the system.
Only the drivers know the inside of the game: see
[acceptdriver.h](../acceptdriver.h). When the game changes, change them and not
the scripts.
