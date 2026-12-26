# Testing in the running game

How to check a statement of these docs in the game itself, with the PCSX2 emulator. Statements that were checked this
way have the tag **(tested)**. Without a version, that is PAL v2.00 (SCES_509.16). The main tests were repeated on NTSC-U
v1.00 (SCUS_971.99) and NTSC-J v1.02 (SCPS_150.37): see [the other versions](#the-other-versions). All of it was done in
PCSX2 2.6.3.

- [Set up](#set-up)
- [The tool](#the-tool)
- [How to make a test](#how-to-make-a-test)
- [Addresses](#addresses)
- [The debug messages of the game](#the-debug-messages-of-the-game)
- [What the messages say](#what-the-messages-say)
- [The other versions](#the-other-versions)
- [What PCSX2 cannot tell](#what-pcsx2-cannot-tell)

## Set up

You need your own disc image and the BIOS of your own console. Keep both, and all save states, out of the repository.

In `PCSX2.ini`, or in the settings with "Show advanced settings":

| Setting | Value | Why |
|---|---|---|
| `EnablePINE` | `true` | lets other programs read and write the memory of the game |
| `PINESlot` | `28011` | the default, which the tool looks for |
| `EnableCheats`, `EnableWideScreenPatches` | `false` | the game must be the one on the disc |
| `Renderer` | `13` (software) | the picture that is nearest to the console |

PINE serves **one program at a time**. A second one waits and then fails with a timeout, so stop a `watch` or `log`
before you start another command.

Make a save state in each level that you work on. A test that starts from a save state can be repeated exactly.

## The tool

`tools/pcsx2_probe.py` needs only Python 3 and a running game. It sees by itself which of the three versions runs.

| Command | What it does |
|---|---|
| `status` | level, game mode, and place, state and movement of the hero |
| `read ADDRESS [COUNT] --type f32` | prints values. Types: `u8`, `s16`, `u16`, `s32`, `u32`, `f32` |
| `write ADDRESS VALUE... --type f32` | changes values |
| `watch ADDRESS [COUNT] --type f32` | prints them each time they change |
| `mobys CLASS` | every moby of a class: its number, address, state and place |
| `place X Y Z` | puts the hero there |
| `level N` | flies to level N, also when it is not open yet. Press Start to skip the flight |
| `menu` | opens the hidden [debug menu](datamining.md#2-the-i-5-debug-menu-game-mode--1), and on PAL brings its letters back |
| `log [--level N]` | prints the [debug messages](#the-debug-messages-of-the-game) of the game |

Example: is the hero in the state that the page says?

```sh
python3 tools/pcsx2_probe.py place 291.3 392.3 36.3
python3 tools/pcsx2_probe.py status
```

## How to make a test

1. **Write down what you expect** if the statement is true, and what if it is false. If both look the same, it is no
   test.
2. **Run it unchanged first.** Load the save state, do the steps, change nothing. This is what you compare with.
3. **Change one thing**, load the same state, do the same steps.
4. **Change something that must have an effect.** To show that a field is unused, fill it with 1000 and see nothing
   happen, then do the same with a field next to it that is used. If that shows nothing too, the test is broken.
5. **Do it again.** Once can be chance.

Things that work well:

- **Hide an object** to see what it looks like: set the bit `1` in its flags (`Moby.flags`, +0x34) and compare two
  screenshots. Do this for one object or for the class.
- **Take the collision away**: write 0 to `Moby.collision` (+0x94).
- **Set a state**: write `Moby.state` (+0x20), a byte. The `switch` of its update function takes over in the next frame.
- **Move the hero**: write the place many times in a row for a second or two, as the game moves the hero back. `place`
  does this. The hero falls from there, so give a place just above the ground.
- **Give things**: the flags of items, special items and skill points are bytes, one for each.

Things that go wrong:

- **An address of the wrong program.** While a level runs, its own program lies over the main one. A function or a
  variable of the level has another address in each level: look in `config/overlays`. The addresses in the table below
  are the same in all levels, but for those that say otherwise.
- **Memory that has two owners.** The cameras share one buffer for their state. Check `Camera.id` before each write.
- **Writing half a value.** The game runs on while you write. Write a word at once.

## Addresses

| PAL v2.00, NTSC-J | NTSC-U | Type | What |
|---|---|---|---|
| `0x15EE84` | `0x15ED84` | s32 | the level now, 0 to 18 |
| `0x15F6A8` | `0x15F5C4` | s32 | the game mode: 0 play, 2 scene, 3 menu, 6 flight, -1 debug menu ([gameplay.md](gameplay.md)) |
| `0x15F6A4`, `0x15F6BC`, `0x15F650` | `0x15F5C0`, `0x15F5D8`, `0x15F570` | s32 | to change the level: its number, then 1, then 1 |
| `0x15EE98` | `0x15ED98` | s32 | bolts |
| `0x13F450` | `0x13F350` | `Hero` | the hero (`g_hero`) |
| `0x13F4D0` | `0x13F3D0` | f32 x 3 | the hero's place (+0x80) |
| `0x13F740` | `0x13F640` | f32 | the height of the water there (+0x2F0) |
| `0x1414D4` | `0x1413D4` | s32 | the hero's state, `HERO_STATE_...` (+0x2084) |
| `0x1414DC` | `0x1413DC` | s32 | the hero's movement, `HERO_MODE_...` (+0x208C) |
| `0x1416F8` | `0x1415F8` | s32 | health (+0x22A8) |
| `0x13D490` | `0x13D388` | u8 each | special items (`gSpecialItems`) |
| `0x13D510` | `0x13D408` | u8 each | skill points (`gSkillPoints`) |
| `0x13D5C8` | `0x13D4C0` | u8 each | items that the hero has |
| `0x13DE48` | `0x13DD40` | u8 each | levels that are open |
| `0x160058` | `0x15FFD8` | pointer | the array of mobys, 0x100 bytes each. On levels 0, 5, 14 and 16 of PAL and NTSC-J it is `0x160098` |

NTSC-J has the data where PAL v2.00 has it, but its code lies elsewhere. These addresses come from the code: the same
instruction of the same function was read in both programs, in all 19 levels, and all agreed. Only
`0x15F570` was not found so; it was tried in the game.

Fields of a moby: place +0x10, state +0x20, flags +0x34, collision +0x94, class +0xA6, number +0xAC. The state 253 means
that it was deleted.

## The debug messages of the game

The authors printed messages with `printf`. On the disc that function is empty (`STUB_printf`), but the game still calls
it, with all the texts and numbers. The command `log` puts a jump to a small logger in the empty function, and reads what
arrives.

- Each level has its own copy of the empty function, and loading a level brings it back. The tool therefore writes the
  jump again and again while a level loads.
- The logger lies at `0xE0000` to `0xF0304`, and what `menu` needs up to `0xF0504`.
  The game did not touch that memory in our tests.
- It changes the memory of the running game, so do not measure time while it is on.

```sh
python3 tools/pcsx2_probe.py log --level 6
```

## What the messages say

The messages of a level load, seen on all 19 levels (tested):

### Memory of each level

At the end of a load the game prints how it used the 32 MB. In KB, and the end of the memory that is in use in MB:

| Level | program | ground | collision | shared vram | mobys | ties | shrubs | hero | end (MB) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 Veldin 1 | 1993 | 1104 | 781 | 4247 | 3348 | 1854 | 282 | 3932 | 24.7 |
| 1 Novalis | 2170 | 2373 | 1622 | 6362 | 5398 | 3470 | 576 | 2975 | 31.3 |
| 2 Aridia | 2052 | 1778 | 1108 | 5306 | 6136 | 1724 | 258 | 2827 | 29.6 |
| 3 Kerwan | 1992 | 2581 | 3544 | 4485 | 4683 | 2196 | 212 | 2673 | 31.5 |
| 4 Eudora | 2008 | 1745 | 1221 | 4461 | 6214 | 2824 | 403 | 2828 | 28.3 |
| 5 Rilgar | 2241 | 2335 | 2627 | 4734 | 4766 | 4864 | 195 | 3111 | 32.0 |
| 6 Blarg Station | 2156 | 5191 | 1166 | 4712 | 4733 | 4561 | 362 | 2800 | 32.0 |
| 7 Umbris | 2232 | 2191 | 1710 | 4519 | 4835 | 2081 | 258 | 3052 | 27.8 |
| 8 Batalia | 2158 | 1176 | 976 | 4938 | 5710 | 1672 | 59 | 3212 | 28.6 |
| 9 Gaspar | 2153 | 1281 | 2393 | 3997 | 4358 | 2198 | 181 | 2679 | 29.4 |
| 10 Orxon | 2029 | 2330 | 1993 | 3934 | 4609 | 3023 | 269 | 2763 | 28.8 |
| 11 Pokitaru | 2229 | 2386 | 2404 | 4897 | 4499 | 2975 | 249 | 2967 | 31.0 |
| 12 Hoven | 2156 | 3210 | 1737 | 4895 | 4600 | 2746 | 148 | 3337 | 31.3 |
| 13 Gemlik Base | 2163 | 3059 | 2875 | 5796 | 5186 | 2354 | 269 | 2796 | 31.7 |
| 14 Oltanis | 2158 | 2340 | 4051 | 4556 | 4814 | 2417 | 213 | 2887 | 31.4 |
| 15 Quartu | 2038 | 4056 | 1563 | 5176 | 4785 | 3916 | 182 | 2920 | 31.9 |
| 16 Kalebo III | 2025 | 3285 | 2454 | 4699 | 4453 | 2170 | 200 | 2917 | 31.1 |
| 17 Fleet | 2071 | 2890 | 2882 | 4875 | 3957 | 1990 | 49 | 3272 | 29.1 |
| 18 Veldin 2 | 2094 | 2713 | 2528 | 5162 | 4481 | 2439 | 338 | 3184 | 31.6 |

"program" is the code of the level, "ground" the terrain (`tfrag geom`), "shared vram" the textures, "hero" the
animations of Ratchet (`ratchett seqs`). Four rows are the same everywhere: `os` 1024 KB, `hud` 400, `gadget buffer` 192 and
`part insts` 128. `vu chain bufs`, the lists of what to draw, are 2816 to 3584 KB. Rilgar and Blarg Station are
full to the last tenth of a megabyte; Veldin 1 has 7 MB free.

Before that comes one line for each class of moby with its size, the biggest first. The biggest of all is the
Snagglebeast of Umbris (1106), 1030 KB; Ratchet has 188. Do not trust a negative size,
nor the class numbers without sense that Veldin 1 prints: the function takes a size from the row after it, which can be
empty, and it reads past the end of the list (BUG in `print_moby_class_sizes`).

### Mistakes that the game reports

| Level | Message | What it means |
|---|---|---|
| Eudora | `moby 427, instance 185 requires both path fields to run!!! DELETING MOBY FROM LEVEL!!` | one Blarg trooper has no path, so it is deleted at the start |
| Rilgar | `Captain Quark has no Hero Detect Cuboid!`, `has not Cutscene moby`, `has not Segment Switch` | the Qwark placed there has none of what his code looks for |
| Umbris, Gemlik Base | `Captain Quark has not Cutscene moby` | the same, one part |
| Umbris | `Moby 871 mas extra mines in group 4 compared to mine count in pVar 7`, and for groups 5, 16 and 18 | the four mine groups have more mines than their vars say |
| Gaspar | `Tried to create moby and couldn't. Time: 368, oClass: 417` | there is no free place for one more moby for a moment, so pieces of the splash of an asteroid are left out |
| Orxon | `internal moby sound mismatch on moby 1229` | the loader finds that the sounds of the Blarg saucer do not fit |
| Orxon | `TJB - No env sample point found!` | the place has no light sample near |
| Orxon | `M794 485 trigger 1 = NO MOBY! (-1)` and more | not a mistake: a force field lists its five switches, and unused ones are -1 |
| Quartu | `*Error: Moby 28(Footsoldier) with no introPath. UID: 505 - RAR` | one soldier has no path to come in on |

Each was seen in one visit to the level, from the load until the hero could move. More messages can come later in a level;
all texts are in [mobys.md](mobys.md) and [datamining.md](datamining.md#5-per-level-strings-and-npc-names).

## The other versions

These tests were done again on NTSC-U v1.00 and NTSC-J v1.02, each from a save state in the level. All gave the same
result as on PAL v2.00 (tested):

- Kalebo III: the skill point of the grind rail counts without staying on the rail.
- Rilgar: a race again has the music of the level.
- Kerwan: a ship whose time ends in sight of the camera stays away.
- Umbris: the hero can stand on all four pillars. In 12 seconds there nothing hit, and on the ground all 4 health were gone
  in 10.
- Hoven: ground type 13 freezes, and the arc lamps kill by electricity. Gaspar: the lava burns. Fleet: the shots of the
  turrets kill by electricity.
- Six of the 91 hidden codes, one or more of each kind. The table of the codes is the same in all three.

All 19 levels were visited on both, with the debug messages on. The mistakes in the table above are in all three
versions. The memory is nearly the same: its end differs by 0.2 MB at most, but on the Fleet NTSC-U ends
0.8 MB earlier. NTSC-U has slightly other collision data on a few levels, such as Eudora and Orxon.

Only one thing was different: the letters of the debug menu are missing on PAL v2.00
([why](datamining.md#21-in-the-running-game)).

## What PCSX2 cannot tell

- **What was meant.** The game shows what the code does. That something is a mistake, or was cut, stays a guess.
- **Names.** The strings of the disc have a few, the memory has none.
- **Exact speed.** The emulator is not exact in the time that work takes, so slowdown and loading times need a console.
- **PAL v1.00.** It has the serial of v2.00, but other addresses. It was not tested, and the tool refuses it.
