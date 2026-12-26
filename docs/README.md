# Docs

Every doc of this repository, by folder. New here? To learn how the game works, read [game/README.md](game/README.md).
To work on the code, read [setup.md](build/setup.md) and [building.md](build/building.md), then
[how to check a change](game/conventions.md#6-verifying-a-change).

## build/: build and check the match

| Doc | What it covers |
|---|---|
| [setup.md](build/setup.md) | Set up Windows, macOS or Linux, with and without the container |
| [building.md](build/building.md) | Build, checks, data in C, moving files, format |
| [versions.md](build/versions.md) | PAL v2.00, PAL v1.00, NTSC-J and NTSC-U |
| [overlays.md](build/overlays.md) | Level code |
| [toolchain.md](build/toolchain.md) | Compilers and assemblers, and why each is used |
| [build-fidelity.md](build/build-fidelity.md) | Every step between the compiler and the image |
| [containers.md](build/containers.md) | The build and Ghidra containers |

## contributing/: write and review code

| Doc | What it covers |
|---|---|
| [workflow.md](contributing/workflow.md) | Match a function, from start to finish |
| [style.md](contributing/style.md) | How the C should look |
| [refactor.md](contributing/refactor.md) | Clean up matched C without breaking the match |
| [reviewing.md](contributing/reviewing.md) | What to check in a PR |
| [includes.md](contributing/includes.md) | Include order and function headers |
| [names.md](contributing/names.md) | How symbols get readable names |
| [nonmatching.md](contributing/nonmatching.md) | Near-misses and how they are kept |
| [gdscript.md](contributing/gdscript.md) | Rules for `.gd` scripts |

## game/: how the game works

[game/README.md](game/README.md) is the way in: where to start, the words that all pages use, and one row for every
page and level with what it covers.

| Doc | What it covers |
|---|---|
| [README.md](game/README.md) | Start here: where to begin, the words, all pages and levels, which page belongs to which folder |
| [tour.md](game/tour.md) | For new readers: one jump, from the button to the picture, through the real code |
| [testing_in_game.md](game/testing_in_game.md) | Testing in the running game with PCSX2 |
| [architecture.md](game/architecture.md) | The program, the levels, dispatch tables, where to look for what |
| [system.md](game/system.md) | Start, main loop, loading, flight, controller |
| [gameplay.md](game/gameplay.md) | Game modes, time, missions, messages |
| [ui.md](game/ui.md) | Menus, map, HUD, help desk, vendor |
| [render.md](game/render.md) | How a frame is drawn |
| [effects.md](game/effects.md) | Particles, explosions, lights, rain and skies |
| [audio.md](game/audio.md) | Sounds, music, speech |
| [sound_driver.md](game/sound_driver.md) | The sound library 989snd and its commands |
| [camera.md](game/camera.md) | The camera code |
| [mobys.md](game/mobys.md) | Mobys (game objects) |
| [pvars.md](game/pvars.md) | The private data of mobys |
| [hero.md](game/hero.md) | The hero: the order of a frame, the states, and what each level has |
| [hero_motion.md](game/hero_motion.md) | How the hero moves, jumps, hangs and is hit |
| [hero_items.md](game/hero_items.md) | The items of the hero: switching, the Wrench, the Swingshot |
| [weapons.md](game/weapons.md) | The weapons: shots, damage, ammo, gold versions |
| [shared_objects.md](game/shared_objects.md) | Objects that many levels have: bolts, crates, gold bolts, teleporters, doors, water, ships |
| [shared_enemies.md](game/shared_enemies.md) | Enemies and scenery that more than one level uses |
| [data-structures.md](game/data-structures.md) | The main records |
| [conventions.md](game/conventions.md) | Conventions in the code, and how to check a change |
| [core.md](game/core.md) | The libraries in `src/core`: SDK, C library, sound driver |
| [disc_and_memory_card.md](game/disc_and_memory_card.md) | The disc, the memory card and what a save holds |
| [movie.md](game/movie.md) | Movie player code and the MPEG library |
| [assets.md](game/assets.md) | Level data and the Godot export |
| [asm-classification.md](game/asm-classification.md) | Which code was assembly in the original |
| [datamining.md](game/datamining.md) | Findings from data mining: button codes, debug menu, leftovers |
| [datamined-reverse-engineering.md](game/datamined-reverse-engineering.md) | Strings of the executable |

The levels, by number:

| No. | Doc | What it covers |
|---|---|---|
| 0 | [veldin1.md](game/veldin1.md) | Veldin, first visit |
| 1 | [novalis.md](game/novalis.md) | Novalis: its missions, enemies, ships and objects |
| 2 | [aridia.md](game/aridia.md) | Aridia: the hunt for Skid McMarx, its enemies, lifts and hints |
| 3 | [kerwan.md](game/kerwan.md) | Kerwan: the train, its enemies, taxis and people |
| 4 | [eudora.md](game/eudora.md) | Eudora: its robots, ships, bolt cranks, doors and hints |
| 5 | [rilgar.md](game/rilgar.md) | Rilgar: its doors, taxis, enemies, the flood and the hoverboard race |
| 6 | [blarg_station.md](game/blarg_station.md) | Blarg Station: the escape, the shuttle, Fred |
| 6 | [blarg_alien_queen.md](game/blarg_alien_queen.md) | Blarg Station: the boss |
| 7 | [umbris.md](game/umbris.md) | Umbris: its objects |
| 7 | [umbris_snagglebeast.md](game/umbris_snagglebeast.md) | Umbris: the boss |
| 8 | [batalia.md](game/batalia.md) | Batalia: its missions, the three who talk, the big cannon, the gunships and the other enemies |
| 9 | [gaspar.md](game/gaspar.md) | Gaspar: the airships, the shuttle, the turret |
| 10 | [orxon.md](game/orxon.md) | Orxon: as Clank and as Ratchet, doors, enemies |
| 11 | [pokitaru.md](game/pokitaru.md) | Pokitaru: the resort owner, the sewers, the enemies and the flight in the jet |
| 12 | [hoven.md](game/hoven.md) | Hoven: the turret and the Planetbuster, the anklebiters, the troopers and helicopters, the water |
| 13 | [gemlik.md](game/gemlik.md) | Gemlik Base: its objects |
| 13 | [gemlik_starfighter.md](game/gemlik_starfighter.md) | Gemlik Base: the fight with Qwark's starfighter |
| 14 | [oltanis.md](game/oltanis.md) | Oltanis: its objects, enemies, the grind race |
| 15 | [quartu.md](game/quartu.md) | Quartu: the fight of Giant Clank, the gates and the factory |
| 16 | [kalebo3.md](game/kalebo3.md) | Kalebo III: the grindrails, the test dummies, the CEO and the race |
| 17 | [fleet.md](game/fleet.md) | Drek's fleet: the fighter jet and the turrets, the shuttle, the robot dogs and the traps inside the ships |
| 18 | [veldin2.md](game/veldin2.md) | Veldin at the end of the game: the level and its scenes |
| 18 | [veldin2_drek.md](game/veldin2_drek.md) | Veldin: the last boss |

## agents/: AI agents

| Doc | What it covers |
|---|---|
| [agent-workflow.md](agents/agent-workflow.md) | How agent waves run |
| [worker.md](agents/worker.md), [queue.md](agents/queue.md) | Worker instructions |
| [llm-decomp-instructions.md](agents/llm-decomp-instructions.md) | Decompiling with an LLM |
| [levers.md](agents/levers.md) | What closes a near-miss |
| [long-functions.md](agents/long-functions.md) | Working on long functions |
| [permuter.md](agents/permuter.md) | The permuter (not in use for now) |
| [sibling-decomps.md](agents/sibling-decomps.md) | Related projects and porting |

## history/: how we got here

| Doc | What it covers |
|---|---|
| [decomp-progress.md](history/decomp-progress.md) | Progress log and solved problems |
| [notes/](history/notes/) | Old investigations: one file per hard function, plus compiler studies |

## Where things are

| Path | What it holds |
|---|---|
| `src/core/` | Kernel, libc, CD, graphics, sound and other low-level code, by system |
| `src/game/` | Game code, by system. These files are the original compile units, so they are not split |
| `src/overlays/` | Level code: one folder per level, and `shared/` for code in many levels |
| `src/data/` | Data in C: names, types and owners. Values come from your baserom at build time |
| `src/versions/` | Functions that differ too much in US, JP or the other PAL build for an `#if` in the shared file (`us_pal_v1/`: in both US and PAL v1.00) |
| `include/` | `structs/`, `enums/`, function headers, and `names/` (generated) |
| `config/` | Symbol names, file lists, version maps, and the counts CI checks |
| `tools/` | Build and checks. `tools/tidy/` holds the scripts that clean up the source |
| `tools/old/` | Tools no longer in use |

## Checks

| Command | What it does |
|---|---|
| `bash tools/check_all.sh` | Everything: build, all versions, reports, format and counts |
| `python3 tools/gate_loop.py` | The same, and it reverts any file that breaks a match |
| `bash tools/land_pr.sh BRANCH` | Merges a PR once its newest commit passes |
| `python3 tools/ratchets.py --check` | Counts of things to reduce. They may only go down |
| `python3 tools/check_toolchain.py` | The compilers in `toolchain/` are the right ones, by checksum |
| `python3 tools/check_sections.py` | The contents lists of the big files fit the files |
| `python3 tools/fakematch_scan.py --check` | Every fakematch site has a row in `config/fakematch.tsv` |

## What is left

What could still read better. Counts are of 2026-12-22.

| What | Left | Why |
|---|---|---|
| Fakematch sites | the 8 `marked` rows of `config/fakematch.tsv`, in 7 functions | The natural forms tried so far change the code. In `update_tesla_beam` and `process_pad_input` only the order of the places on the stack is left; it follows the number of instructions that gcse sees |
| Fake bases | 260 places in shared C, 17 in version copies | `VIA_BASE(g_hero)` reaches a global through a base. `tools/tidy/fake_bases.py` tested each one it can place: the plain name gives other code |
| Globals declared as `short` | 162 declarations | Real shorts, read as two types, or other code with the real type. `tools/tidy/gp_scalars.py` (and `--arrays`) converts the rest |
| Local structs | `local_struct_typedefs` in `config/ratchets.json` | Types that one file uses. One that two files need moves to `include/structs/` |
| Moby class numbers | 46, 402, 821, 867, 869, 881, 1045, 1390 | Cut from the game: no level of any version has their update function, and the PAL disc has no model of them. The other classes without a name are mostly debris |
| Hero states | 0x50 and what `OLD_HOVERBOARD` was | Nothing starts them ([hero.md](game/hero.md#open-questions)) |
| Sound numbers, and some animation numbers | those without a name in the code | No name data exists. The animations named so far come from the state that starts them. A sound name has to come from listening |
| Data of the executable | 779 of 1,784 blocks are plain words or bytes | The code names 278 only as bytes or `u32`, does not name 278 at all, and takes only the address of most others. About 110 have a type in the code that does not fit the block. `tools/tidy/data_view_types.py --why` lists those; `tools/data_in_c.py set-type` gives a type by hand |
| Data of the levels | 6,923 of 19,685 blocks are plain words or bytes | 5,296 are numbers, 4,888 records, 2,472 text and 106 pointers. Of the plain ones, no code names 4,517, and 1,648 hold several variables ([overlays.md](build/overlays.md#level-data)). `tools/tidy/level_data_types.py` takes the types from the code; run it again when the code learns a new one |

No raw offsets are left: the code reaches records by field.
