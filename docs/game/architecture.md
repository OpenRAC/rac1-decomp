# Architecture of the game code

Layout and runtime flow of *Ratchet & Clank* (PS2, PAL v2.00, `SCES_509.16`). C conventions:
[conventions.md](conventions.md); the byte-exact rule: [README](README.md#the-one-rule). *(inferred)* marks a reading
of the evidence, not something a table or matched function states.

## 1. The binary

`SCES_509.16` is a MIPS R5900 ELF. `config/splat.yaml` splits it into two code segments:

| Segment | vram | What it holds | Sources |
|---|---|---|---|
| `core` | 0x100080 | VU microcode (`vutext`), then `core_text` from 0x112380: Sony SDK libraries, newlib, the 989snd sound library, libgcc, start-up and the main loop; plus `core_data`, `core_rdata`, `core_bss` | `src/core/` (by library, e.g. `src/core/mpeg/demux.c`), `src/libgcc/` |
| `main` | 0x15ED80 | the game program: `core_lit`, `lit` (0x15F000), `bss`, `data`, the three level vtables (`lvl_vtbl`, `lvl_camvtbl`, `lvl_sndvtbl`) and `text` from 0x1E9080 | `src/game/` |

Object-to-address maps in retail link order (read by the Makefile, linker script and tools):
`config/core_text.objects` (start address per object, boundaries from retail's `0xCDCDCDCD` linker fill; column 3
`ee29` marks the 49 SDK objects built with Sony's 2.9-ee) and `config/text.objects` (game objects, e.g.
`build-sn/game/system/bmain.o 0x001E9808`).

Compilers ([toolchain.md](../build/toolchain.md)): SN Systems GCC 2.95.3 (build v1.14) for game code; Sony's
2.9-ee-991111 for SDK objects and libgcc.

### Original source file names

Each `src/game/*.c` header comment gives the original C++ unit, e.g. `bmain.cpp in the original source; text
0x1E9808-0x1E9E70`; compiled as C, it gives the same code. Evidence:
[datamined-reverse-engineering.md](datamined-reverse-engineering.md). Game units in link order
(`config/text.objects`): actuator, bloaders, stub, bmain, transition, camera, effects, cmecpu, collproc, draw,
drawquad, fastfunc, framebuf, freeze, help, hud, init, initonce, lights, loaders, map, menu, memcard, miscproc,
missionfunc, mobyfunc, mobyproc, mobyutil, music, stream, pad, partproc, partupd, pause, shadowproc, shrubfunc,
shrubproc, skyfunc, skyproc, sound, space, stash, tfragfunc, vuchain, tfragproc, tiefunc, tieproc, update, vendor,
then `movie/*` (MPEG player; see [movie.md](movie.md)).

## 2. Level overlays

`main` only runs before the first level loads. **Each of the 19 levels ships its own, larger build of the game
program** that replaces all of `main`; `core` stays resident ([assets.md](assets.md) "Code overlays",
[overlays.md](../build/overlays.md)). A level's code is seven records, dumped by `tools/overlays.py dump` to
`baserom/overlays/level_NN/` (`manifest.json`). Level 00:

| Record | Address | Bytes |
|---|---|---|
| `lit` | 0x15F000 | 11,968 |
| `bss` | 0x161F00 | 16,816 |
| `data` | 0x166100 | 542,000 |
| `vtbl` | 0x1EA680 | 1,284 |
| `camvtbl` | 0x1EAB00 | 160 |
| `sndvtbl` | 0x1EAC00 | 24 |
| `text` | 0x1EAD80 | 1,078,552 |

`lit` starts at 0x15F000 and `$gp` is 0x166D00 in every level; the other records are packed per level, so one function
sits at different addresses in different levels. ParseBin (`ParseBin`) copies the records and returns the entry point;
`main` calls it.

### Level index to planet

Levels go by index `NN` everywhere except the source directory ([overlays.md](../build/overlays.md#levels)):

| NN | Dir | NN | Dir | NN | Dir |
|---|---|---|---|---|---|
| 00 | `l00_veldin1` | 07 | `l07_umbris` | 14 | `l14_oltanis` |
| 01 | `l01_novalis` | 08 | `l08_batalia` | 15 | `l15_quartu` |
| 02 | `l02_aridia` | 09 | `l09_gaspar` | 16 | `l16_kalebo3` |
| 03 | `l03_kerwan` | 10 | `l10_orxon` | 17 | `l17_fleet` (Drek's Fleet) |
| 04 | `l04_eudora` | 11 | `l11_pokitaru` | 18 | `l18_veldin2` |
| 05 | `l05_rilgar` | 12 | `l12_hoven` | | |
| 06 | `l06_blarg` (Blarg Station) | 13 | `l13_gemlik` | | |

### Function kinds

`config/overlays/functions.tsv` lists each distinct level function (deduplicated with address fields masked,
`identity()` in `tools/overlays.py`) with kind, size, fingerprint, level count and places (`level:address`).

| Kind | Count | Meaning | Name | C lives in |
|---|---|---|---|---|
| `exe` | 753 | same code as an executable function | `func_XXXXXXXX` | `src/game/` |
| `shared` | 1,959 | in two or more levels, not in the executable (1,155 in all 19) | `func_LNN_XXXXXXXX` | `src/overlays/shared/` (141 files) |
| `level` | 1,466 | in exactly one level | `func_LNN_XXXXXXXX` | `src/overlays/lNN_<planet>/` |

`NN` is the lowest level with the function (*canonical level*), `XXXXXXXX` its address there.

Overlay files are named after the **executable unit they follow in link order** plus their first function
(`weapon_hud_and_counters.c`), not their subject ([overlays.md](../build/overlays.md) "Plan" step 2):
`hero_water_and_ground_motion.c` holds hero code (1.17 MB of level code lies between `help` and `hud`), `vendor_*.c`
many moby updates. The grouping is provisional.

### The dispatch tables: which function updates moby class N

Three tables per level ([overlays.md](../build/overlays.md#roles); class binding in
[mobys.md](mobys.md#binding-classes-to-update-functions)):

| Record | Entry | Terminator |
|---|---|---|
| `vtbl` | 12 bytes: `{oClass, update function, pointer to a 6-word table}`, one per moby class in the level | oClass -1 |
| `camvtbl` | 20 bytes: `{camera id, init, activate, update, exit}` | id -1 |
| `sndvtbl` | 8 bytes: `{id, function}` | id -1 |

`tools/overlays.py names` decodes them into `config/overlays/names.tsv`: roles `UpdateMoby_<oClass>`,
`Init/Activate/Update/ExitCamera_<id>`, `SoundFunc_<id>`, with levels. Many roles means generic (e.g. the empty
`Profile_Mark` in `src/game/system/stub.c`); `tools/dossier.py` writes the role into a worker's `CONTEXT.md`. Recipe
(class 726):

```sh
grep -P '^726\t' tools/extract/moby_classes.tsv          # 726  novalis_elevator
grep -oP '^\S+(?=\t.*UpdateMoby_726:)' config/overlays/names.tsv   # func_L01_002BB068
grep -oP 'UpdateMoby_726:[0-9/]+' config/overlays/names.tsv      # levels 01/03/13
grep -rln func_L01_002BB068 src/overlays                         # shared/water_pool_and_sand_mouse.c
```

## 3. Frame and engine flow

### Boot and level start

In short; [system.md](system.md) has the details.

- `main` (core) loads the start program and later each level with ParseBin, and calls what it loaded.
- The start program: `startlevel` in `src/game/system/bmain.c` sets the machine up, shows the title screen and the
  first films (`play_title_movie`), and starts the load of the first level.
- A level: `run_level_main_loop` (`src/overlays/shared/level_runtime_and_menus.c`) runs until the player leaves. Each
  frame it looks at the [game mode](gameplay.md#game-modes) and calls what belongs to it. For the game itself that is
  `update_play_frame`: mobys, hero, particles, camera, sound, lights, HUD, and then `draw_whole_frame` draws.

### The moby update loop

`update_visible_resident_objects` in `src/game/moby/mobyutil.c`; see [mobys.md](mobys.md#the-per-frame-update-loop).
Between the steps of a frame there are calls to the empty `Profile_Mark`. *(inferred)* Those were profiler timing
hooks, compiled out of the shipped build.

### Profiler stage labels

Draw stages, in order, from the executable's string table (`config/strings.tsv`, 0x00160D80-0x00160EA0), stages
separated by `|`: render setup | sky texs, sky draw | tfrag texs, tfrag draw (terrain fragments) | tie texs, tie draw
(instanced static geometry) | shrub texs, shrub draw | moby texs, moby draw | effects texs, vu effects, moby effects |
part draw (particles) | post effects, screen overlays, aa blur | debug text.

Update labels: `moby update`, `hero update`, `part update` at 0x00161148 in the executable; `camera update`, `sound
update`, `system misc` only in the level `lit` record (level 00: 0x1610E8, 0x1610F8, 0x15FD78). *(inferred)* The order
is the frame's draw order; `draw_whole_frame` has calls with them, which do nothing in this build.

### The hero and the pad

Field tables: [data-structures.md](data-structures.md).

- **Hero**: global `g_hero`, `struct Hero` (`include/structs/hero.h`). `hero_pos` is the position block.
- **Pad**: `g_controller_state`, `struct PadState` (0x350 bytes, `include/structs/pad.h`).
- **Hero code is level code.** The largest functions are per-level builds of the hero state machine, all matched C:

| Function | Size | File | Comment in source |
|---|---|---|---|
| `hero_update_movement` | 39,324 | `src/overlays/shared/hero_water_and_ground_motion.c` (6 levels) | per-frame movement and physics for the current hero state |
| `l17_hero_update_movement` | 36,168 | `src/overlays/l17_fleet/hero_ground_movement.c` | same, level 17 build |
| `l16_hero_update_movement` | 36,052 | `src/overlays/l16_kalebo3/hero_movement.c` | same, level 16 build |
| `l18_hero_update_movement` | 33,392 | `src/overlays/l18_veldin2/hero_ground_movement.c` | same, level 18 build |
| `hero_update_transitions` | 33,312 | `src/overlays/shared/hero_item_input_and_hud.c` (6 levels) | per-frame transition logic for the current hero state |

`l01_coordinate_hero_frame_update` is in `src/overlays/shared/hero_update_ground_material.c`. Copies that differ in
one constant or offset are separate functions ([overlays.md](../build/overlays.md) "Names"), so a port must run the
build that belongs to the current level.

## 4. What is not C

All functions of the game that came from C or C++ are matched. What is left as assembly was assembly in the original,
or was left over by the linker: `config/handwritten_asm.txt` and `config/linker_remnants.txt`
([asm-classification.md](asm-classification.md)). `progress/` has the numbers for each version ([versions.md](../build/versions.md#totals)).

## 5. Where do I look for X

Readable names come from `config/names.tsv` / `include/names.h`.

| Looking for | Start here |
|---|---|
| Update function of moby class N | `config/overlays/names.tsv` role `UpdateMoby_N`, class names in `tools/extract/moby_classes.tsv` (recipe in [section 2](#the-dispatch-tables-which-function-updates-moby-class-n)) |
| A moby's private state | `Moby.pvars` (0x78) cast to the class's struct in the update function's file; [mobys.md](mobys.md), [pvars.md](pvars.md) |
| Mobys | `CreateMoby`, `DeleteMoby`, `InitMobyInstance`, `MobyAnimProc` in `src/game/moby/mobyfunc.c`, `mobyproc.c`, `mobyutil.c` (loop `update_visible_resident_objects`); `MobyProc` in level code |
| Hero movement and states | `src/overlays/shared/hero_water_and_ground_motion.c`, `hero_item_input_and_hud.c` and their per-level copies (`src/overlays/l1[678]_*/hero_*.c`); `include/structs/hero.h` |
| Controller input | [data-structures.md](data-structures.md#padstate-includestructspadh); `UpdatePad` in `src/game/system/pad.c` |
| HUD | [ui.md](ui.md#the-hud); `update_hud` in `src/game/ui/hud.c`, banks in `src/game/system/loaders.c` |
| Camera | [camera.md](camera.md); `src/game/gameplay/camera.c`, `src/overlays/shared/camera_*.c`, roles `UpdateCamera_<id>` |
| Sound and music | [audio.md](audio.md); `src/game/audio/`, 989snd in `src/core/sound/` |
| Save / memory card | [disc_and_memory_card.md](disc_and_memory_card.md#memory-card), [ui.md](ui.md#the-memory-card); `src/game/system/memcard.c`, `mc_gamedata`, `mc_leveldata` |
| Menus and pause | [ui.md](ui.md); `src/game/ui/pause.c`, `src/game/ui/menu.c` |
| Particles | [render.md](render.md#particles); `src/game/render/partproc.c`, `partupd.c`; level `CreatePart2` / `KillPart` |
| Missions, messages, time | [gameplay.md](gameplay.md); `src/game/gameplay/` |
| Rendering | [render.md](render.md); `draw_whole_frame` (draws a whole frame) in `src/game/render/draw.c` |
| Level loading | [system.md](system.md#loading-a-level); `src/game/system/loaders.c`; on-disc layout in [assets.md](assets.md) |
| A symbol's readable name | `python3 tools/names.py func_001EC7C8`, or a name for the address: `... UpdateAllCameras` ([names.md](../contributing/names.md)) |
| Which file holds function X | `git grep -n NAME -- src`, with the readable name: the definition has no `extern` and no `;`; for level code, `config/overlays/functions.tsv` gives kind and places |
| Retail assembly of X | `asm/nonmatchings/{text,core_text}/func_X.s`, `asm/overlays/func_LNN_X.s` (after `tools/setup_asm.sh`) |
| Strings | `config/strings.tsv` (address, symbol, xrefs, value) |

Other docs: [workflow.md](../contributing/workflow.md) (set-up, iterate, verify, publish),
[build-fidelity.md](../build/build-fidelity.md) (what the build may do).
