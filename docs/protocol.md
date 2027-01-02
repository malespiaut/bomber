# Network protocol

How the programs of one match talk to each other. Version 1.

One game is the **host**, all others are **clients**. Clients talk only to the
host. Messages go through [ENet](http://enet.bespin.org) 1.3.18, over UDP.

The game plays its network matches with it. `src/net/messages.h` holds the messages, `host.h` and
`client.h` the two sides. Not written yet: the list on the local network, spectators, the
dedicated server, and what comes after the host left.

Nothing is encrypted or compressed. ENet knows only IPv4, and so does the game.

## Who decides what

| What | Who |
|---|---|
| Board, bombs, blasts, bonuses, deaths, scores, rounds | The host |
| Rules, map, skin, new round | The host |
| Chance (`Game::Dice`) | The host. Clients never draw for the match |
| Time of the match | The host. Clients follow it |
| Computer players, also those that a client brought | The host |
| Where a human player walks | His own program. The host checks it |
| When a human player puts down a bomb | His own program asks, the host does it |

The host has the only true match. It does not send causes ("player 2 took the
nuclear bonus") but results: each part of the match that is now different. A
client writes them down and never calculates the match itself. So all programs
hold the same match, whatever the delay.

```
 client                                 host
 keys -> own player walks at once
         sample: place, deed  --MOVES-->  checks it, then the rules
                                          compares the match with what
         copy of the match   <-CHANGES--  the clients know
         places of others    <-PLACES---
 picture = copy + own player + own deeds without an answer yet
```

### The time a client sees

All times in messages are milliseconds of the host's match (`Game::Now`).

A client shows the match as it was a moment ago. That time is called **V**:

- V moves with the client's clock, but never past the newest time up to which the
  client has everything: the Time of a `CHANGES` that arrived, or of a `PLACES` whose
  LastChange arrived.
- A change is applied when V reaches its time, never before.
- More than 50 ms behind, V runs at double speed. More than 500 ms behind, it
  jumps to 500 ms.
- When the host leaves, all that has arrived is applied at once. So the last scores are the same for all.

Lost packets make V stop for a moment. They never make a client skip a change.

Measured in `tests/unit/samematch_test.cpp`, with steps of 5 to 20 ms. Nobody had to stand still,
also not two players on one client who hold the bomb key:

| Each way | Lost | The picture is behind |
|---|---|---|
| 0 ms | 0% | 25 ms |
| 100 to 120 ms | 5% | 160 ms |
| 250 to 300 ms | 10% | 440 to 510 ms |

With the last one, a player sometimes dies without having seen the fire, or sees himself burn for a second and
then walks again. With the others that never happened.

### Own player

He walks on the client at once, with the same rules as on one computer
(`MovePlayer`), on the board that the client shows. Every 33 ms, and also in
the step of each deed and of each burn, the client takes a **sample**: V, place,
direction, deed. It takes it before he walks in this step: at this place it looked for fires.
A deed that does nothing in his picture, like a bomb on another one, is no deed: a held key would soon fill all samples.

The client keeps each sample until the host answers it and the answer is in the picture.
Until then the picture also holds what the sample did: the bomb is there, the bonus under the player is
gone. After the answer, only the host's match counts. A refused bomb vanishes.

### Fire

A player burns in the fire that **he** sees. With each sample the host knows V,
and checks the place against the fires of that time, not of now. It keeps the
fires of the last 1000 ms for that.

- V within 100 ms of the last sample: fires that burn at V. A fire lasts 158 ms, so none is missed.
- A longer step: all fires between the two. No time can be skipped.
- No sample that counts for 1000 ms: the last known place counts for the time that
  passed.
- After a new round or a teleport, the check starts with his first sample from the new
  place: he could not see the fires there before. It starts after 1000 ms in any case, or
  one who never answers could not burn. After a refused place it goes on.

The client does the same check in each step. When its player burns, it stops him and shows
him dead at once. The message, the sound and the score come from the host. If
the host does not agree within 1000 ms, he walks again.

Players of the host and bots burn in the fires of now.

## Connection

| | |
|---|---|
| Port | UDP 31998. If it is in use: 31999, 32000, 32001. IANA has given them to nobody (January 2027) |
| Peers of a host | 16: clients, spectators, and those that are not in yet |
| Largest message | 24576 bytes. ENet cuts it into packets and refuses a larger one |
| Lost | Nothing received for 5000 ms |
| Flood | A peer is out with more than 4096 messages at once, or 1000 each second for long. Also with more than 4096 messages, or 1 MB, that wait for an earlier one |

| Channel | Guaranteed | Messages |
|---|---|---|
| Match, 0 | Yes, in order | All that are not below, also `SKIN` |
| Places, 1 | No, older ones are dropped | `PLACES`, `MOVES` |
| Skins, 2 | Yes, in order | `GET`, `BLOCK` |

The files of skins have their own channel: a lost block must not hold up the match.
There is no order between two channels.

## Writing

- Numbers have a fixed size: `u8`, `u16`, `u32`. The lowest byte comes first.
  No structure is sent as it is in memory.
- `text N`: a `u8` with the length in bytes, at most N, then the bytes. Valid
  UTF-8 without control characters.
- `place`: two `u16`, X then Y in pixels. X from 16 to 624, Y from 16 to 464.
- `flag`: `u8`, 0 or 1.
- `cell`: two `u8`, column (0 to 19) and row (0 to 14).
- `player`: `u8`, from 0 to 3. 255 for nobody.
- The first byte is the number of the message, and nothing comes after its last field.
- Times are compared by their difference as a signed number, so that they may pass 2^32.

## Checks

Everything that arrives is hostile.

- A message is read and checked completely before anything is used. One that is too
  short, too long, unknown or has a number out of its range is refused.
- Then the sender and the state must fit: see the table. Else it is refused.
- A refused message changes nothing, and gets no answer.
- The sender is the connection, never a field of the message.
- A host handles at most 200 messages of a peer in one second, and cuts the
  connection of one that sends 1000. A peer without a `JOIN` after 3000 ms
  is cut too, and so is one for which more than 1 MB waits without having arrived.
  The same for one of which more than 1 MB waits, as an earlier message is missing.
- A client that gets a wrong message from its host leaves: its match could differ
  from now on. It also leaves when more than 1 MB of `CHANGES` waits for V. A skin is no
  part of the match: wrong skin messages only stop the transfer.
- `PLACES` can overtake the first `CHANGES`. A client ignores it then, and stays.
- A client is no host: it ends connections that others open to it, except those from `HEIRS`.

## Messages

| No. | Name | From, to | When allowed |
|---|---|---|---|
| 1 | `HELLO` | client, host | First message of a connection, once |
| 2 | `REFUSED` | host, client | Answer to `HELLO` or `JOIN` |
| 3 | `JOIN` | client, host | Right after `HELLO`, once |
| 4 | `WELCOME` | host, client | Answer to `JOIN` |
| 5 | `RULES` | host, client | After `WELCOME`, before the first `CHANGES`. Again when they change |
| 6 | `CHANGES` | host, client | After `RULES` |
| 7 | `PLACES` | host, client | After `CHANGES`, every 33 ms |
| 8 | `MOVES` | client, host | After `CHANGES`, every 33 ms. At least every 500 ms |
| 9 | `CHAT` | client, host | A client with players |
| 10 | `SAID` | host, client | After `WELCOME` |
| 11 | `HEIRS` | host, client | After `WELCOME`, if another one can become host |
| 12 | `LEAVING` | host, client | After `WELCOME`. The last one |
| 13 | `SKIN` | host, client | After `RULES`, once |
| 14 | `GET` | client, host | After `SKIN` |
| 15 | `BLOCK` | host, client | Answer to `GET` |

A host refuses 2, 4 to 7, 10 to 13 and 15, whoever sends them. So nobody but the host can
set rules, map, skin or round.

One table in `src/net/gate.cpp` says who may send what, and how far the two must be. The host also refuses a
`CHAT` or `MOVES` that counts other players than the program has.

The numbers and layouts of `HELLO` and `REFUSED` must never change: all other versions
read them.

### 1 HELLO

| Field | Type | |
|---|---|---|
| Magic | `u32` | 0x424D4F42, the bytes `BOMB` |
| Version | `u16` | Of the client. This one is 1 |

The client does not wait for an answer before its `JOIN`. A host of another version
answers `REFUSED`, and reads nothing more from it.

### 2 REFUSED

| Field | Type | |
|---|---|---|
| Reason | `u8` | 1 other version, 2 not enough places, 3 no spectators, 4 too many spectators, 5 not known here (only for Kind 2) |
| Version | `u16` | Of the host |

The host then ends the connection. The player sees the reason, for reason 1 with
both versions. An unknown reason is shown as "refused".

### 3 JOIN

| Field | Type | |
|---|---|---|
| Kind | `u8` | 0 to play, 1 to watch, 2 back after the host left |
| Count | `u8` | Players: 1 to 4 to play, else 0 |
| *for each* Name | `text 31` | Not empty |
| Team | `u8` | 0 none, 1 red, 2 blue |
| IsBot | `flag` | |

### 4 WELCOME

| Field | Type | |
|---|---|---|
| Id | `u8` | Of this client, 1 to 255 |
| HostId | `u8` | 1 to 255 |
| Migrates | `flag` | 1: another one can become host |
| Game | `text 31` | Name of the game. Can be empty |

### 5 RULES

| Field | Type | Range |
|---|---|---|
| Bonuses | 18 `u8` | Chance of each, `GameOptions::BonusRepart` |
| Starts | 4 `cell` | |
| StartBombs, StartReach, CratePercent, MostBombs, StartMines, KillPoints, SuicidePoints | 7 `u8` | Those of `LimitGameOptions` |
| Flags | `u8` | Bit 0 nuclear takes remote, 1 nuclear removes remote, 2 normal fuse ends reversed, 3 teams. Others 0 |
| ReversedMs, FuseMs, SuddenDeathMs | 3 `u32` | Those of `LimitGameOptions` |
| BotLevel | `u8` | 0 to 3 |
| Map | `text 127` | To show it, and for the next host: the board itself is in `CHANGES`. One plain folder name, or empty |

They count from the next `CHANGES` on. The client does not save them over its own.

### 6 CHANGES

| Field | Type | |
|---|---|---|
| Number | `u32` | The first is 1, then one more each time |
| Time | `u32` | Of the match |
| IsWhole | `flag` | 1: forget the match and the samples, these records are all of it, and V is Time. Only then may Number jump or Time go back |
| NumEvents | `u16` | At most 512 |
| *for each* Event | 5 `u8` | Type, player, column, row, other player |
| NumRecords | `u16` | |
| *for each* Record | | See below |

Sent after each step of the host that changed something, at once. All clients
get the same bytes.

Events are only for the eyes and ears: bomb exploded (1), bonus (2), cow (3),
teleport (4), death (5), beep (6), player killed by other (7), suicide (8), sudden
death (9). Column and row are 0 where they mean nothing, and a player 255.

Each record starts with a `u8`:

| No. | Record | Fields |
|---|---|---|
| 1 | Tile | `cell`, type, bonus, floor picture, blocked: 4 `u8` |
| 2 | Bomb | Owner, slot, `cell`, first picture, LitAt `u32`, reach, trigger reach, must explode |
| 3 | Bomb gone | Owner, slot |
| 4 | Blast | Owner, slot, `cell`, type, LitAt `u32` |
| 5 | Blast gone | Owner, slot |
| 6 | Player | Number, Id of his program, flags, name `text 31`, team, `place`, jump, most bombs, bombs left, reach, mines left, fuse type, FuseAt `u32`, ReversedAt `u32`, kills `u16`, suicides `u16`, rounds `u32` |
| 7 | Player left | Number. Those after him move down by one |
| 8 | Match | Round `u32`, StartedAt `u32`, WonAt `u32`, sudden death, WallsAt `u32`, wall column, seconds left, roster |
| 9 | Score | Index, team, name `text 31`, kills, suicides, rounds: 3 `u32`. Of a player who left, or of his team |

Without a type it is a `u8`. Flags of a player, from bit 0: in the game, dead, bot,
has remote, has fake bombs, keys reversed.

- Pictures of bombs and blasts are not sent: they follow from V.
- **Jump** counts how often the host itself put the player somewhere: new round,
  teleport, refused place. The client then takes the place of the record. In all other
  records the client ignores the place of its own players.
- **Score** of a team: team 1 or 2 and no name, because each program writes "Red" in its own
  language. Of a player: team 0.
- **Roster** counts how often someone joined or left.
- The number of players follows from the records: a player with the next free number is new.
  A higher number is wrong.
- A new place or look alone makes no record: `PLACES` has them.
- "Player left" is alone in its message: the host first sends what changed before.
- Ranges: type of a tile 1 to 3, of a blast 2 or 3, bonus 0 to 17, floor picture 0 to 15,
  blocked 0 to 3, owner below 4, slot below 96 for a bomb and 256 for a blast, first picture
  0, 5, 9, 12 or 13, reach and trigger reach at most 20, must explode 0 to 2, Id from 1,
  team 0 to 2, most bombs, bombs left and mines left at most 96, fuse type 1, 2 or 4,
  sudden death 0 or 1, wall column 0 to 10, seconds left 0 to 5, index of a score below 8.

Worst case, all at once: 300 tiles, 384 bombs, 1024 blasts, 512 events, 4 players and 8 scores
are about 21 kB. That fits in one message. A normal one has less than 200 bytes, a
new round about 2 kB.

### 7 PLACES

| Field | Type | |
|---|---|---|
| Time | `u32` | Of the match, now |
| LastChange | `u32` | Number of the last `CHANGES` sent |
| Roster | `u8` | |
| Ack | `u32` | Last sample of this client that the host handled |
| Count | `u8` | Players, 0 to 4 |
| *for each* Place | `place` | |
| Walk | `u8` | Bits 0 to 3 look (1 to 4: dead is only in the record), 4 and 5 way left or right, 6 and 7 way up or down: 0 none, 1 back, 2 forward |
| Delay | `u16` | To the host and back in ms, 0 for the host's own |

- Time counts when LastChange has arrived. Ack stops the repeating at once, but a sample leaves the
  picture only when V has reached the change of LastChange. Else a bomb could vanish between the
  picture of the client and the record of the host.
- Places that come after a later change are ignored: they could show the round before. Their Ack counts.
- Places count only with the same roster. Between two of them, other players walk on
  (`GuessWalk`).

### 8 MOVES

| Field | Type | |
|---|---|---|
| First | `u32` | Number of the first sample, from 1. They count from 1 after each `WELCOME`. At most one more than the last one that the host handled |
| Players | `u8` | His own human ones, 0 to 4. They are in each sample |
| Count | `u8` | Samples, 0 to 32 |
| *for each* V | `u32` | Never less than in the sample before, never in the future |
| *for each of these players* Place | `place` | |
| Jump | `u8` | The last one he knows |
| Walk | `u8` | As in `PLACES` |
| Deed | `u8` | 0 none, 1 bomb, 2 detonator, 3 mine, 4 fake bomb |

All samples without an Ack are in each message: a lost one costs nothing. At most
1031 bytes, which is one packet. When 32 samples have no answer, or nothing came
from the host for 1000 ms, the player stands still and the game says that it waits.

Spectators send an empty one, as a sign of life.

The host handles each sample once, in order:

1. V below (now - 1000) counts as (now - 1000).
2. Another jump number: the sample is skipped. He did it before he was put elsewhere.
3. The place must be no wall and no crate, and at most 32 pixels from that of the sample before
   (X and Y together), so nobody jumps over a wall. In all, not farther than he can have walked:
   316 pixels per second, saved up for 1200 ms at most, plus 64. Else he is put back
   to his last good place, his jump number goes up, and the rest is skipped. Bombs are
   not checked: he may not have seen a new one.
4. Fire at V, see above. A dead player does nothing more.
5. The deed, where he stands, if his kit allows it. The client has chosen between
   detonator and mine: the host never does one in place of the other.
6. The bonus there, then the mines that see him.

### 9 CHAT and 10 SAID

| Field of CHAT | Type | |
|---|---|---|
| From | `u8` | Which of his own players, from 0 |
| To | `u8` | 0 all, 1 team, 2 one player |
| Player | `player` | For To 2, else 255 |
| Roster | `u8` | With an old one, a message for To 2 is refused: it would reach another player |
| Text | `text 127` | Not empty |

| Field of SAID | Type | |
|---|---|---|
| From | `player` | 255 for the host's console |
| To | `u8` | As above |
| Text | `text 127` | Not empty |

The host sends it only to programs that have such a player, and not back to the one
that wrote it: that one shows it at once. A team message needs a team. The quick messages
F1 to F8 are normal chat. Spectators cannot write.

- Each program sends 5 at once at most, then one each second, and tells its player when it is too
  much. The host takes 10 at once from a client: after a lost packet, those of some seconds arrive together.
- The host sends the last `CHANGES` before `SAID`. The client shows a text when V has
  reached that change: before, From could be another player.

### 11 HEIRS

| Field | Type | |
|---|---|---|
| Count | `u8` | 0 to 15 |
| *for each* Id | `u8` | 1 to 255 |
| Address, port | `u32`, `u16` | As the host sees them. 192.168.1.2 is 0xC0A80102. Address 0: same computer as the host. Below 224.0.0.0: no groups. No port 0 |
| CanHost | `flag` | 0 for spectators |

In the order of the successors: who joined first. Sent again after each change.

### 12 LEAVING

| Field | Type | |
|---|---|---|
| Reason | `u8` | 1 the host leaves, 2 too many messages |

### 13 SKIN, 14 GET, 15 BLOCK

| Field of SKIN | Type | |
|---|---|---|
| Name | `text 127` | Folder in `skins/`. Empty: the default skin, without files |
| Count | `u8` | Files, 0 to 16. 0 when the host does not send skins: who has the folder can still use it |
| *for each* Name | `text 63` | |
| Size | `u32` | 1 to 16 MB. 32 MB for all files |

| Field of GET | Type | |
|---|---|---|
| File | `u8` | Its place in `SKIN`, 0 to 15 |
| From | `u32` | First block, 0 to 13981 |

| Field of BLOCK | Type | |
|---|---|---|
| File, number | `u8`, `u32` | Exactly the next one |
| Size | `u16` | 1200, the last block less. Not 0 |
| Data | bytes | |

## A game from start to end

**Joining.** The client connects, then sends `HELLO` and `JOIN`. The host answers `WELCOME`,
`RULES`, `CHANGES` with the whole match, `HEIRS`, `SKIN`. Without an answer
within 5000 ms the player reads that there is no game at this address. That is also
what he sees of a game that has ended.

Two players can have the same name. They share one line of the last scores, as on one computer. Programs
behind one address differ by their port.

**During a match.** New players are on the list and have a score at once. They are dead
until the next round, and watch. When only one played, his round ends 3 seconds
later by the normal rule, and the new one starts for all.

**New round.** The host makes the board and starts. Everything is in one
`CHANGES`. Nobody waits for anybody.

**Sudden death.** The host's time decides. Walls arrive as tiles, deaths as events
and records. A player who says that he is where a wall just fell dies too, although the host thought him beside it:
else he could stay in the wall, and the round would never end. The countdown is in the match record.

**Scores.** Kills, suicides and rounds are in the player record. Who leaves gets a
score record, so that the last table is the same for all.

**Leaving.** A client ends its connection. Or the host hears nothing for 5000 ms. Then
the host takes away his players with their bombs, and the match goes on. Two of a team that leave together
both count in the score of their team.

**The host leaves.** See below. After `LEAVING` it ignores what still arrives, so that nothing changes any more.

### Spectators

They get all the host's messages and have no place among the players. Samples and chat of
theirs are refused. At most 8. They count neither for the rounds nor for the free places.

### Dedicated server

A host without own players. Nothing else differs, but it is never replaced: it has
Migrates 0. While nobody plays, no rule runs, but its time goes on.

## The list on the local network

These are single UDP packets, not messages of ENet, on the ports of the game.

A client that shows the list sends a question to 255.255.255.255, to each of the
4 ports, once a second. A host answers the sender. A game that did not answer for 3000 ms
leaves the list.

| QUESTION | |
|---|---|
| Magic | The 8 bytes `BOMBER?` and 0 |
| Version | `u16` |
| Filler | Zeros, to 128 bytes in total |

| ANSWER | |
|---|---|
| Magic | The 8 bytes `BOMBER!` and 0 |
| Version | `u16` |
| Name, map | Two `text 31`, the map is cut to fit |
| Players, places, spectators | 3 `u8`: how many play, how many more fit, 1 if watching is allowed |

- A question of another size is ignored. The answer is never longer than the question:
  nobody can use a host to flood another one. A host answers 20 each second at most.
- The address of the game is the sender of the answer.
- A game with another version is in the list, but cannot be joined.
- A client keeps 64 games at most.

## Skins

The host offers its skin in `SKIN`. It does not change during a game. A client that uses the
host's skin and has it loads it at once. It asks for it only if it has no folder with this name
and allows downloads. **It never changes a skin that it has.** Without the skin it plays with its own one.
The match never waits.

The client asks for 8 blocks with one `GET`, or for the rest of a file. When they are all there, it asks for the next,
50 times each second at most. Nothing for 10 seconds: it gives up. The host answers only a `GET` for the next
block that this client has not had, one each 20 ms at most: nobody can ask for the same again and again.

With so little on the way, the match keeps its place on a slow line. Measured with 1 Mbit/s and 30 ms each way: a skin of
1.3 MB takes 23 seconds, and the picture is 76 ms behind instead of 59. With 32 blocks it would be 230.
On a fast line it is 480 kB each second at most.

Everything must fit before the first `GET`, else there is no transfer:

- The name of the skin is one plain folder name, the names of the files are plain
  file names (`IsPathPart`). The name of the skin does not start with `~`. No message holds a path.
- Only `.bmp`, `.wav` and `.txt`. No name twice, without looking at capitals.
- Sizes as above.

The host reads the files once, at the start. When they are more or larger than that, it offers the name only.

The files stay in memory until the last one is complete. Then they go into the new folder
`skins/~recv`, which gets its name at the very end. A start of the game removes
`~recv`, and the game never lists it. To save and load a skin stops the picture for a quarter of a second
(measured under Wine), so this waits until a round starts or the players of this computer are dead. A link in its place is removed, not followed. So a transfer that stops leaves nothing. What is in the files is checked when they
are loaded, before decoding: a picture of 512x512 at most, a sound of 47 seconds.

## When the host leaves

Only with Migrates 1. Else, or when nobody can follow, everyone is told and
goes back to the menu.

**What each one knows.** Every client has the whole match, the rules and `HEIRS`
at any time. So no data has to be saved when the host goes. A program is known
by its address and port: each program uses one UDP port for all it does, so
the new host sees the port that the old one saw. No password is needed, and nobody can take
the place of another one without his address. An address 0 stands for the address
at which one reached the old host.

**Who follows.** The first of `HEIRS` with CanHost 1.

**Steps.**

1. The host sends `LEAVING`, after its last `CHANGES`, and goes when it has arrived, or after 1000 ms. Who is not in
   yet loses the connection, and reads that there is no game.
   Or it is silent for 5000 ms. The match stands still from now on for all.
2. The heir applies all changes that it has, also those that V has not reached, and sets V to
   the last one. This copy is now the true match, with V as its time. It takes away the players of the old host, and keeps the others.
3. It sends an empty packet to each address of `HEIRS`, so that its own firewall lets
   their answers in. Then it waits for them.
4. The others connect to the heir and send `HELLO`, and `JOIN` with Kind 2. An heir that
   is not yet host waits with its answer: `LEAVING` may reach it later. If it still hears the old host
   2000 ms after the `JOIN`, it answers reason 5.
   Who gets reason 5 lost only his own line: he is told, and goes back to the menu.
5. Each gets `WELCOME`, `RULES` and the whole match, as if it joined, and keeps its
   Id and players. All jump numbers go up: everybody stands where the heir saw him.
6. When all are back, or after 5000 ms, those that are missing are taken away. The match goes
   on, and everyone is told who the host is. Who comes later must join as a new player.

**The heir is gone too.** Who gets no answer within 5000 ms, after which the heir
must have answered, tries the next one. When it is his own turn, he becomes the host, and waits 5000 ms longer for each
heir before him.

After step 5 a new host leaving is the same case again.

An heir whose own line to a living host broke cannot know it. He goes on alone, in a match of his
own, and the others go on without him.

A quit loses nothing. After a crash, the match is the one that the heir had: the last
change can be missing when it reached only others.

This works on a local network, or where the players can reach each other. Behind a home
router, a player is often lost here.

## Difficult cases

Delay: 100 ms for each way.

**Two players on one bonus.** A and B step on it at the same moment. On both screens it
is gone at once. The host handles the sample that comes first, say A's: A gets the bonus, the
tile changes. At B's sample nothing is there. B sees his kit unchanged. The bonus never counts twice.

**Death and a bomb in the same step.** Fire comes before the deed, on the client as on
the host. He burns: no bomb. If the host alone sees him burn, his bomb vanishes from his screen. He put
it down in an earlier sample: it stays, as on one computer.

**Remote detonator.** The client sends "detonator". The host blows up his oldest remote
bomb at that moment. He sees it 200 ms after the key. A chain has already blown it up:
nothing happens. In no case does he put down a mine instead. When the samples of the bomb and of the
detonator come so late that the host handles both in one step, nothing happens either.

**Chain of bombs.** Only the host runs it. Each step is one `CHANGES`. Everybody
sees the same order, and the same owner gets the points.

**Teleport.** The host draws player and cell, and raises his jump number. His samples from before
hold the old number and are skipped: what he did in this fifth of a second is lost. It is safe too:
neither the old place nor the new one can burn him.

**A bot on the host** sees the match of now and has no delay. It sees human clients
where they were about 100 ms ago, as all others do.

**The line of a client is dead for 2 seconds.** The others see him walk on for 250 ms, then stand.
After 1000 ms the host lets him burn where he stands. His own screen stops after 1000 ms
too. Then his samples, 1 second at most, arrive at once. Places count as far as he can have walked. Bombs are put
down now. If he burnt meanwhile, nothing counts. He stays in the game: the limit is 5000 ms.

**The host leaves in the middle of an explosion.** Blasts, burning crates and hit bombs are in the
copy of the heir, with their times. Its time goes on from V. So the blast
burns its rest, and the chain goes on.

## Another version

Each change of a message raises Version by one, but for `HELLO` and `REFUSED`, which never change. Host and client must have the same.
There is no list of old versions: who is refused reads both numbers.

## What the protocol does not do

- No protection from a player who changes his program to dodge better. He can choose
  his way within the speed limit, and hold V back by 1000 ms, so that he knows each fire one second
  before he must have left it. He cannot walk through walls nor take what is not there.
- No secrets: who can read the network can read the chat. A changed program can show what is under the crates and
  which bombs are fake. With Migrates 1 each player gets the addresses of the others.
- No help for players behind routers, no IPv6.
