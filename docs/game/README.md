# How the game works

Guide to the game code of Ratchet & Clank (PS2, PAL, SCES-50916), for contributors and for the native PC port that
imports this C. Every fact here comes from this repository: the C, the data and the assembly.

## Where to start

**You are new to the code.** Take the [tour](tour.md): it follows one press of a button through the code until
Ratchet jumps on the screen.

**You want to know how the game works.** Read the [words](#words) below, then
[gameplay.md](gameplay.md) (what happens in a frame), [mobys.md](mobys.md) (the objects) and [hero.md](hero.md) (the
player). After that, any level page shows how the parts work together; [novalis.md](novalis.md) is the first full level.

**You want to change code.** Set up the build with [building.md](../build/building.md). Read
[architecture.md](architecture.md) for where things are ([section 5](architecture.md#5-where-do-i-look-for-x) is a
list of "where do I look for X"), and [conventions.md](conventions.md) for why the code looks as it does.
[A change from start to finish](conventions.md#6-verifying-a-change) says how to check what you did.

**You look for one level or one thing.**

| You look for | Go to |
|---|---|
| a level: its enemies, objects, missions, boss | [Levels](#levels) |
| a weapon | [weapons.md](weapons.md) |
| a gadget, the Wrench, the Swingshot | [hero_items.md](hero_items.md) |
| bolts, crates, teleporters, doors, ships | [shared_objects.md](shared_objects.md) |
| an enemy that several levels have | [shared_enemies.md](shared_enemies.md) |
| an object of which you know the class number | `config/overlays/names.tsv`: `UpdateMoby_<number>` gives its function and its levels ([how](architecture.md#the-dispatch-tables-which-function-updates-moby-class-n)) |
| a function whose name you know | `git grep -n NAME -- src include` |

## The one rule

**Byte-exact matching decompilation**: every C function compiles with the original SN Systems GCC 2.95 toolchain to
the retail bytes ([build-fidelity.md](../build/build-fidelity.md)), so it behaves 1:1 with the PS2 game, bugs and
quirks included (speedrun routes depend on them). Edits to matched code are type, name and comment changes that keep
identical bytes ([verify](conventions.md#6-verifying-a-change)). When a comment and the code disagree, the code is
what retail does. A port changes mechanisms (endianness, pointer width, hardware access), not observable results,
outside the matched C where possible.

## Words

All pages use these words.

| Word | Meaning |
|---|---|
| moby | any object of the game: the hero, an enemy, a bolt, a crate, a shot, a lift, also unseen things that only run code. One `struct Moby` each. More in [mobys.md](mobys.md) |
| class, oclass | the kind of a moby, a number (`Moby.oclass`, the names `MOBY_CLASS_...` in `include/enums/moby_class.h`). A number in brackets or in a column "Class" is this one |
| #352 | one placed moby: its place in the list of mobys of the level |
| update | the function that runs once a frame for each moby of a class |
| pvars, vars | the private data of one moby, behind `Moby.pvars`. Each class has a layout of its own. [pvars.md](pvars.md) |
| state | `Moby.state`: what the moby does now. The `switch` in most update functions is over it, and state 0 sets the moby up |
| command | `Moby.command`: a number by which mobys talk to each other. A button sets its own, and a door looks at it |
| group | a list of mobys of the level, so that code can ask for all of them (`Moby.group`) |
| cuboid | an unseen box in the level. Code asks "is the hero in it?" (`is_point_in_cuboid`). There are also spheres and cylinders |
| path | a list of points in the level that something moves along, or a border on the ground |
| joint | a movable part of a model, such as the head or a wheel. Code turns joints on top of the animation |
| mission | an entry in the list of goals of a planet. It is done when its byte in `saved_mission_state` is 255 (`MISSION_DONE`) |
| level number | 0 to 18, in the [table below](#levels). `NN` in names such as `func_L05_...` is the same number |
| overlay | the program of one level. Each level has its own copy of the whole game code ([why](architecture.md#2-level-overlays)) |
| shared | code in `src/overlays/shared`: more than one level has it |
| unit, metre | the length 1 in the coordinates of the game. The pages also call it a metre; that it was meant as one is assumed |
| checkpoint | the state to which the game goes back when the hero dies |

**Frames and ticks.** The game counts time in frames, 60 or 50 a second. A *tick* is meant to be 1/60 second. Level code writes times
in ticks, as `scale_ticks(n)`, and the pages give the n. At 60 Hz n ticks are n frames, at 50 Hz n / 1.2: 60 ticks are
50 frames there, which is one second too ([more](gameplay.md#frames-and-time)). `src/game/` uses
`scale_game_frame_count(n)` for the same. Speeds are not affected: they are given for a second.

**How sure a statement is.** Each page has tags, and says which statements have none. Two pairs of tags mean the same:

| Tag | Meaning |
|---|---|
| (code), (seen in game code) | read from the C or the assembly |
| (data), (measured) | read from the level data of PAL v2.00: placed mobys, their vars, paths, texts, models |
| (assumed), (inferred) | a guess that fits, without a proof |
| (tested) | seen in the running game: PAL v2.00 in PCSX2. How: [testing_in_game.md](testing_in_game.md) |
| (public) | from public documents, which the page names |
| BUG | a mistake of the original game. It stays, as the code must match |

Most things were read and not tried. What has the tag (tested) was checked in the running game.

## Pages

| Page | What it covers |
|---|---|
| [testing_in_game.md](testing_in_game.md) | How to check a statement in the running game with PCSX2: the tool, addresses, the debug messages of the game, the memory of each level |
| [architecture.md](architecture.md) | Segments, source layout, the 19 level programs, dispatch tables (which function updates moby class N), boot, profiler stages, "where do I look for X" |
| [system.md](system.md) | Start, main loop, memory, loading a level, the flight between levels, the controller |
| [gameplay.md](gameplay.md) | Game modes, the order of a frame, frames and time (50 and 60 Hz), missions, messages that stop the game |
| [ui.md](ui.md) | Title screen, menus, map, HUD, help desk, vendor |
| [render.md](render.md) | How a frame is drawn: the packet, its order, textures, light, sky, particles, text |
| [original_bugs.md](original_bugs.md) | Bugs of the original game: what a player can notice, and what matters for a port |
| [effects.md](effects.md) | Effects of the levels: particles, explosions, glints, point lights, sights, rain, the sky of each level |
| [audio.md](audio.md) | Sounds, sound boxes, music, speech: the game's side |
| [sound_driver.md](sound_driver.md) | 989snd: how commands reach the IOP, the command list, volume groups, who has the disc |
| [camera.md](camera.md) | Cameras: the types, a frame, the state, functions and callers, rules for editing the code |
| [mobys.md](mobys.md) | Moby lifecycle, save ids, animation fields, class-to-update tables, class ids named by debug strings; what mobys share: collision, walking, paths, hits, bolts, trails, joints, pieces |
| [pvars.md](pvars.md) | The private data of mobys: where the structs are, and the ones that come from Wrench |
| [hero.md](hero.md) | The hero: the order of a frame, states and control modes, jumps, water, rails, Clank and Giant Clank, what each level has, and the differences between the versions |
| [hero_motion.md](hero_motion.md) | How the hero moves: steering, slopes, ledges, jump heights, idle and joined animations, being hit |
| [hero_items.md](hero_items.md) | How an item is chosen, drawn, used and put away; the attacks and the throw of the Wrench; the Swingshot |
| [weapons.md](weapons.md) | Every weapon: how it is fired, how its shot flies, hits and hurts; ammo and gold versions |
| [shared_objects.md](shared_objects.md) | What many levels have: bolts, crates, gold bolts, teleporters, checkpoints, Gadgebots, doors, water, ships and creatures; which level has which |
| [shared_enemies.md](shared_enemies.md) | Enemies, spawners and scenery whose code more than one level uses: what each does, its health and damage |
| [data-structures.md](data-structures.md) | Which record is where, and what the headers do not say: vectors, `Moby`, `MobyClass`, the hero, `PadState`; pad bits and input; globals |
| [conventions.md](conventions.md) | Symbol names, declarations that decide the code, shared headers, provenance, checking a change |
| [core.md](core.md) | The libraries in `src/core`: Sony's SDK, newlib, 989snd; what each offers and who uses it |
| [disc_and_memory_card.md](disc_and_memory_card.md) | The start of the program, reads from the disc, the memory card and what a save holds |
| [movie.md](movie.md) | The movie player: rules for its code, and how the MPEG library works |
| [assets.md](assets.md) | The files on the disc: level data, models, textures, and the export to Godot |
| [asm-classification.md](asm-classification.md) | Which code was assembly in the original, and what the linker left over |
| [datamining.md](datamining.md) | Retail leftovers: button codes, debug menu, profiler, dev paths, NPC names, designer errors, memory budget, SDK versions |
| [datamined-reverse-engineering.md](datamined-reverse-engineering.md) | Strings of the executable: names of original source files, messages and the functions that use them |

## Levels

| No. | Page | What it covers |
|---|---|---|
| 0 | [veldin1.md](veldin1.md) | Veldin, first visit: Clank, the hints, the robots and their beams, the sky |
| 1 | [novalis.md](novalis.md) | Novalis: the missions, birdbots and peckbots, the ships, the ship of Agnogg and its scenes, doors, water, what can be broken |
| 2 | [aridia.md](aridia.md) | Aridia: the hunt for Skid McMarx, the sand sharks and their nests, the Constructorbots, the transport pod, the lift car, the elevators, the hints and the machines in the background |
| 3 | [kerwan.md](kerwan.md) | Kerwan: the train, the ships in the sky, the robot dogs and rocket robots, the mine layers, the taxis and the lift, Big Al, Helga and the Robot Qwark, the moving ramps and the hints |
| 4 | [eudora.md](eudora.md) | Eudora: the bolt cranks and what they move, the Big Axebot, the circular saw robots, the Blarg troopers, the woodcut bots, the ships, the doors, the Suck Cannon, the lieutenant and the hints |
| 5 | [rilgar.md](rilgar.md) | Rilgar: the gates, doors and bridges of the sewers, the drain covers, the lift, the taxis, the hoverboard race and its camera, the floor buttons, the RYNO salesman, the hints, the sharkigators, the Extermibots and tanks, the flood and the Hydrodisplacer pools |
| 6 | [blarg_station.md](blarg_station.md) | Blarg Station: the red button, the escape, the shuttle, Fred, the containment tubes, the fences, the doors, the force fields, the lift and the small objects around them |
| 6 | [blarg_alien_queen.md](blarg_alien_queen.md) | Blarg Station, the boss: the Alien Queen fight (stages, attack, damage), the alien snappers and the bridge panels |
| 7 | [umbris.md](umbris.md) | Umbris: the taxi platforms, the scenes, the water, the doors, the Bombomatics, the Sharkigators, and the bridges and attacks of the boss fight |
| 7 | [umbris_snagglebeast.md](umbris_snagglebeast.md) | Umbris, the boss: the Snagglebeast fight (stages, attacks, damage), the two Umbris mines, the arena pillars and the machine-gun turret |
| 8 | [batalia.md](batalia.md) | Batalia: the missions, the commando, the deserter and the plumber, the big cannon and the four gunships, the tanks, the bomb throwers, the gates, the shuttle and the fires |
| 9 | [gaspar.md](gaspar.md) | Gaspar: the airships and their refueling stations, wrecks, lifts, the shuttle, the turret, the asteroids |
| 10 | [orxon.md](orxon.md) | Orxon: the level as Clank and as Ratchet, doors and Bot-Devices, force fields, toxic crabs, Screamers, saucers, the gun |
| 11 | [pokitaru.md](pokitaru.md) | Pokitaru: the resort owner and the boats, the bridges and doors, the sewers, the Puffoids, the flight in the jet against the oil tankers |
| 12 | [hoven.md](hoven.md) | Hoven: the turret and the ship with the Planetbuster, the anklebiters, the troopers and helicopters, the homing mines, the water reservoirs, the electric arcs and barriers |
| 13 | [gemlik.md](gemlik.md) | Gemlik Base: the story, the lifts, doors and switches, the force fields and their towers, the turrets, the Robosquawkers, the commandos, the poison vessels and the water |
| 13 | [gemlik_starfighter.md](gemlik_starfighter.md) | Gemlik Base, the boss: the fight with Qwark's starfighter, the hero's jet, the stages, the tractor beam, the escorts and the asteroids |
| 14 | [oltanis.md](oltanis.md) | Oltanis: the storm, the lift, the taxi and the other ways through the city, the searchlights and turrets, the hovertanks, the grind race, Sam and Qwark, the statue |
| 15 | [quartu.md](quartu.md) | Quartu: the fight of Giant Clank with the helicopters and Ultra-Mechs, the gates, the factory, the secure area, the Codebot slot |
| 16 | [kalebo3.md](kalebo3.md) | Kalebo III: the grindrails, the test dummies and their rooms, the wall buttons and barriers, the Helpdesk lady, the taxis, the chompers, the CEO and what is special in their hoverboard race |
| 17 | [fleet.md](fleet.md) | Drek's fleet: the fighter jet, the turrets and the Blarg ships, the shuttle, the beams, blades, doors and lifts, the robot dogs, the hints and skill points |
| 18 | [veldin2.md](veldin2.md) | Veldin at the end of the game: the pools, the barriers, the rocket tanks, the scenes and the shot of the Deplanetizer |
| 18 | [veldin2_drek.md](veldin2_drek.md) | Veldin, the last boss: the robot of Drek (phases, states, attacks), its arenas, the platforms, the locks and the Gadgebots |

A level page describes the code that only this level has. What it shares with others is in
[shared_objects.md](shared_objects.md) and [shared_enemies.md](shared_enemies.md).

## Which page for which folder

| Folder | Pages |
|---|---|
| `src/core/` | [core.md](core.md); also [sound_driver.md](sound_driver.md) (`sound/`), [disc_and_memory_card.md](disc_and_memory_card.md) (`cdvd/`, `storage/`, `mc/`), [movie.md](movie.md) (`mpeg/`) |
| `src/libgcc/` | [core.md](core.md), [toolchain.md](../build/toolchain.md) |
| `src/game/audio/` | [audio.md](audio.md) |
| `src/game/gameplay/` | [gameplay.md](gameplay.md), [camera.md](camera.md) |
| `src/game/math/` | the comments in `fastfunc.c`; the helpers for time in [gameplay.md](gameplay.md#frames-and-time) |
| `src/game/moby/` | [mobys.md](mobys.md) |
| `src/game/movie/` | [movie.md](movie.md) |
| `src/game/render/` | [render.md](render.md), [effects.md](effects.md) |
| `src/game/system/` | [system.md](system.md), [disc_and_memory_card.md](disc_and_memory_card.md) |
| `src/game/ui/` | [ui.md](ui.md) |
| `src/overlays/lNN_.../` | the page of the [level](#levels) |
| `src/overlays/shared/` | by subject: `hero_*` [hero.md](hero.md), [hero_motion.md](hero_motion.md), [hero_items.md](hero_items.md); weapons [weapons.md](weapons.md); enemies [shared_enemies.md](shared_enemies.md); objects [shared_objects.md](shared_objects.md); effects [effects.md](effects.md); cameras [camera.md](camera.md); sound [audio.md](audio.md); menus [ui.md](ui.md); helpers of mobys [mobys.md](mobys.md#what-mobys-share); level loading [system.md](system.md#loading-a-level) |
| `src/data/` | [Data in C](../build/building.md#data-in-c), [level data](../build/overlays.md#level-data) |
| `src/versions/` | [versions.md](../build/versions.md#shared-and-version-specific-c) |

A file name in `src/overlays/shared` often names only one thing of what is in the file. Search for the function, not
for the file.

## Known problems

- Some names do not fit what the function does. Where a page or a comment says so, trust the comment and the code.
- String addresses in `config/strings.tsv` for the literal and data ranges are addresses in the executable. Each level
  lays those records out differently, so the xref columns there are unreliable.

## Sources

Everything comes from this repository: the matched C, the headers, `config/`, the generated assembly and `baserom/`.
The third-party US decompilation is "the NTSC decomp". Provenance notes ("Adapted from ... (GPL-3.0)") are licence
credit and stay.
