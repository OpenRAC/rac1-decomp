# Objects of many levels

Bolts, crates, gold bolts, teleporters, Gadgebots, doors, water, ships and other objects (mobys) that more than one
level has, and a few of one level whose code is in the same files. The code is in `src/overlays/shared`; each level
that needs it has its own copy in the game. Weapons are in [weapons.md](weapons.md), the hoverboard, taxis, floor
buttons and searchlights in [rilgar.md](rilgar.md), and how a moby works in [mobys.md](mobys.md).

Where facts come from: **(code)** read from the C, and so is all without a tag; **(data)** read from the placed mobys of
PAL v2.00; **(assumed)** a guess that fits. Nothing was tested in a running game.

Times are in [ticks](README.md#words), or seconds; distances are metres of the game (assumed). A cuboid is an unseen box in
the level. "Gone" mobys are remembered in the save file by `Moby.save_id`. A number in brackets is the class.

Levels: 0 Veldin, 1 Novalis, 2 Aridia, 3 Kerwan, 4 Eudora, 5 Rilgar, 6 Blarg Station, 7 Umbris, 8 Batalia, 9 Gaspar,
10 Orxon, 11 Pokitaru, 12 Hoven, 13 Gemlik, 14 Oltanis, 15 Quartu, 16 Kalebo III, 17 Fleet, 18 Veldin, second visit.

## Where to find what

| File | Objects |
|---|---|
| [bolts_and_wrench.c](../../src/overlays/shared/bolts_and_wrench.c) | bolts, the vendor machine, the moby of the camera, the wind, the Wrench |
| [crates_and_veldin_ship.c](../../src/overlays/shared/crates_and_veldin_ship.c) | crates, Infobot, Horny Toads, smoke and fire, flash lights, the crashed ship |
| [moby_drops_and_death.c](../../src/overlays/shared/moby_drops_and_death.c) | what comes out of a crate or an enemy |
| [gold_bolts_and_teleporters.c](../../src/overlays/shared/gold_bolts_and_teleporters.c) | gold bolts, teleporters, checkpoints, scene triggers, slides, the helper of the Sonic Summoner in some levels |
| [gadgebot_containers_and_frog.c](../../src/overlays/shared/gadgebot_containers_and_frog.c) | Gadgebots, frogs, iris doors, energy spheres, death volumes |
| [doors_and_bridges.c](../../src/overlays/shared/doors_and_bridges.c) | timed pads, doors, bridges |
| [trespasser_pad_and_background_ships.c](../../src/overlays/shared/trespasser_pad_and_background_ships.c) | Trespasser locks, escalators, Swingshot targets, ships in the distance |
| [electric_water.c](../../src/overlays/shared/electric_water.c) | electric water, rings, the pad of Giant Clank |
| [water_pool_and_sand_mouse.c](../../src/overlays/shared/water_pool_and_sand_mouse.c) | water with waves, bolt cranks, amoeboids, the sand mouse, gold weapon cases, bolts in the ground, traffic |
| [ripple_patches.c](../../src/overlays/shared/ripple_patches.c) | the start of water with waves |
| [ship_pickup_and_rocket.c](../../src/overlays/shared/ship_pickup_and_rocket.c) | ammo, health and rockets of ships |
| [linked_moby_transforms.c](../../src/overlays/shared/linked_moby_transforms.c) | parts that move with another moby |
| [music_box_voices.c](../../src/overlays/shared/music_box_voices.c) | boxes with a sound |
| [trigger_switches_and_hoverboard.c](../../src/overlays/shared/trigger_switches_and_hoverboard.c) | see [rilgar.md](rilgar.md) |

## Bolts (13 to 16)

`bolt_update`. The four classes are worth 1, 5, 20 and 50. A bolt falls (`BOLT_FALLS`), bounces off walls, lands with a
little hop on ground that is flat enough (`BOLT_LANDS`) and lies there turning (`BOLT_LIES`), also on ground that moves.
When the hero is near enough it flies to them in a curve (`BOLT_FLIES`) and is collected. A bolt that came with the
level is gone for good then. Loose ones far away and out of sight are deleted when few mobys are free. When there is no
room to make a bolt, its value goes straight into the count.

Bolts lie in every level but Gaspar, Gemlik and Quartu (data).

Enemies and crates leave bolts by `SetDeathBits`: the moby counts as gone, and its bolts come out, a quarter more or
less. They fly straight to a hero on the hoverboard, and to one in a long jump within 4 metres, or when fewer than 50
mobys are free. `spawn_randomized_bolt_drop` in
[moby_path_and_manipulators.c](../../src/overlays/shared/moby_path_and_manipulators.c) picks how many. Challenge
mode doubles them. When the mission of the moby is done already, the number also depends on how many bolts the player gets in a
minute, from five times as many to a tenth: the table is in [mobys.md](mobys.md#bolts).

## Crates

`crate_update` is in [morphoray_chicken_and_drones.c](../../src/overlays/shared/morphoray_chicken_and_drones.c), its
helpers in `crates_and_veldin_ship.c`. Crates that stand on each other are linked and fall together; one that comes down
on the hero breaks.

| Class | Crate | Placed (data) | What comes out |
|---|---|---|---|
| 500 | bolt | 3795 | bolts |
| 501 | Nanotech | 214 | a ball of health |
| 502 | metal | 315 | bolts |
| 505 | Oom-oom | 608 | bolts. It ticks and blows up when the hero touches it or something hits it: 2 metres for the hero, 3 for others |
| 511 | ammo | 431 | ammo |

Ammo is of a weapon that the vendor has and the hero owns: first one that is not full, then any that takes ammo, and
the Bomb Glove when the hero has none. One comes out, or two one time in five. A Nanotech crate can ask that the hero
died some times in the mission; until then it is not there. In the second Veldin 687 crates come back at each visit
(data).

## Gold bolts (1134)

`gold_bolt_update`, 40 in all (data). It turns until Ratchet (not Clank) is within 3 metres (2 in height), goes to their
hand, and the camera moves while they hold it up. Then it counts as found and the game is saved. With
`GoldBoltVars.no_scene` that happens at once. A gold bolt that was found is not there again.

## Teleporters (1135)

`teleporter_update`, in the levels 1, 7, 8, 12, 13, 16 and 18 (two each) and 17 (ten; data). The hero stands on it and
presses Triangle. Its three parts (315) move up and lean out, a ring of light gets small around the hero, and they come
out of the other one of the pair, which then closes. One that is hidden comes out when the hero is in its box, or when
the code of a level asks for it, and is saved. Some are only there in challenge mode.

## Checkpoints and other triggers

| Class | What | Placed (data) |
|---|---|---|
| 805 | checkpoint (`checkpoint_update`): the hero comes back here after they die. Its box may count only for Clank, only for Ratchet, or only on foot. It can end a mission | levels 1 to 18 |
| 737 | trigger of a camera scene (`camera_scene_trigger_update`): puts the hero in a place and holds the camera at another one for a time. Plays once. `Moby.command` 1 starts it too, but a second time it ends at once (a bug) | 1, 2, 3, 7, 10, 13 |
| 832 | limits of the Visibomb (`visibomb_limits_update`): the missile ends after 1.5 seconds outside of 20 zones | one in 1 to 15 and 18 |
| 679 | slide (`slide_path_update`): a path that carries a hero who slides | 1, 5, 8, 15 |
| 1039 | death volumes (`respawn_volume_update`): 32 boxes to fall to death in, 32 that kill at once. Not on a flight with the fighter jet | 6, 8, 13, 18 |
| 1504 | point light that changes its colour (`flickering_point_light_update`) | 1, 6 |
| 774 | the plumber (`the_plumber_update`): gives the coordinates of Aridia, and the game is saved | 1 |

The explosive shot of Novalis (686) and its pieces of rock are in the same file; see [novalis.md](novalis.md).

## Infobot (750)

`infobot_update`, in the levels 1, 3, 6, 7, 10 and 17 (data). It waits in its place, leads the hero from stop to stop,
or circles over the train of Kerwan until that stops. The hero takes it by coming near: it opens its planet, ends its
mission and plays its scenes and movie, then the game is saved. One of a planet that is open already is not there.

## Gadgebots (857)

`GadgebotUpdate`, on Blarg Station (4) and Orxon (31; data). Only for Clank. Each is in a container (302) until
something breaks that. With Triangle the player gives an order (`GadgebotOrder`) to those near Clank: follow, stay,
attack or use. The colour shows the order.

| Order | What they do |
|---|---|
| follow | go after Clank, but not through a door that is still shut |
| stay | stand |
| attack | share the creatures near them: each creature gets as many Gadgebots as it has health when unhurt |
| use | go to the nearest thing within 12: a Bot-Port (1301) moves them to its exit, a Bot-Device (1302) takes them in |

A hit of an enemy throws a Gadgebot: it explodes, and a new one stands where it started, not in a
container. They are gone when
their mission is done. [orxon.md](orxon.md) has the Bot-Devices.

### What else is in those levels

| Class | What | Placed (data) |
|---|---|---|
| 827 | frog (`frog_update`): wanders near its home, chases and bites. After it dies, one with lives left waits out of sight until a frog spawner lets it out again (Blarg Station). The Suck Cannon takes it, the Taunter calls it | 6 (169), 10 (24) |
| 1021 | iris door (`iris_door_update`): eight blades that turn away. Opens for the moby in `IrisDoorVars.opener`, else for a hero within 6. By itself it never shuts again | 6, 17, 18 |
| 1038 | holder of an energy sphere (`energy_sphere_holder_update`). A hit breaks the sphere (1040); then `Moby.command` is 1, and force fields and fences that hang on it go off. This is saved; on Orxon it lasts only when the mission is done too | 6, 10, 17 |

## Pads, doors and bridges

A **timed pad** (886, Umbris 21 and Hoven 9; data) is one of a group of three. The hero has to step on all three, in any
order, within 15 seconds. Some are on walls: there a wall jump does it. The ticks get faster. When all are pressed they
blink, and their mission is done.

A **door wing** (`door_update`) looks at the state of another moby: it slides open when that is in one state, and shut
when it is in another. It stays open when its mission is done. A **bridge** (`bridge_update`) works in the same way and
takes along who stands on it. In both the sounds at the end of the way are mixed up (a bug of the game).

| Level | Classes | They look at |
|---|---|---|
| Umbris | doors 1063, 1078, 1079, 1131 | timed pads, or a checkpoint |
| Umbris | bridge 1129 | the Snagglebeast |
| Gemlik | doors 129, 130 | elevators and enemies |
| Gemlik | doors 182, 183 | Trespasser locks (615) |
| Gemlik | door 360, bridges 104, 106 | other mobys of the level |

An **escalator** (296, 652, 653; `escalator_update`; Aridia and Hoven) carries what stands on it, 2.5 metres per second.
After 3 seconds (data) it slows down and goes the other way at once. Some always go the same way: all on Aridia, and
some on Hoven (data).

An **elevator** (726, 1141; levels 1, 3, 10, 13) takes the hero along a path and back.

A **bolt crank** (280; levels 1, 4, 8): the hero grabs it with the Wrench and Square and walks round it. When it is
turned all the way it sinks into the ground, and what belongs to it is on. When the hero lets go before, it turns back.
Nobody can grab it while an enemy is near.

A **Trespasser lock** (615; levels 2, 4, 6, 8, 11, 13, 18) needs the Trespasser in hand. Up and down choose one of three
rings, left and right turn it by 30 degrees. When light reaches all targets for a second it is open; that is saved when
the pad has a mission.

## Things for the gadgets

| Class | What | Levels (data) |
|---|---|---|
| 758 | Swingshot target | 2 to 5, 7, 10 to 18 |
| 803 | Swingshot target to swing from | 2 to 7, 9 to 11, 13 to 16, 18 |
| 605 | bolts in the ground, for the Metal Detector (585): it finds the nearest one while the hero is in the area of the place | 1 to 18, about 20 each |
| 304, 1456 to 1465 | case with a gold weapon (`gold_weapon_case_update`): the hero talks to it to buy the weapon. Half of them sell only in challenge mode | 1, 13 |
| 604, 437 | house of the Sonic Summoner's helper, and the helper | house: 1 to 6, 8, 11, 12, 14 |
| 1818, 1633 | another form of that helper, with its shots | the same levels |
| 1005, 1016 | the Trespasser, and the Hydrodisplacer, to pick up | 2; 6 |
| 1428 | the Codebot, to pick up | 17 |

The helper comes out of its house when the hero uses the Sonic Summoner near it. It follows them and shoots at enemies.
After 90 seconds or 100 shots it goes home. In the levels there is a 1818, never a 437 (data).

## Water

**Water with waves** is a pool of tiles. Novalis, Rilgar, Umbris, Pokitaru, Hoven and Gemlik have it. The level sets up
its tiles (`pool_init_tiles`, `pool_bind_tile`), moves them once a frame and draws them; `pool_splash` makes a round
wave. `struct PoolTile` in `include/structs/water_pool.h` has the heights.

**Electric water** (655, Quartu and the Fleet) goes off for a moment every few seconds. While it is on, a hero in it
gets a shock. A switch turns it off for 60 or 80 seconds (data), with a clock on the screen.

**Rings** (1209, Quartu 9 and the Fleet 6; data): the hero swims through all of a group in time. They are green when
done, and it is saved.

**Sheets of water** (1405 to 1409, 1426, 1565, 1567; levels 15 and 17) have ripples and do nothing else.

## Ships

| Class | What | Where (data) |
|---|---|---|
| 1212, 1213 | ships in the distance (`background_ship_1_update`, `background_ship_2_update`): fly along a path, one hit destroys them. A skill point for 3 on Aridia, and 5 on Gaspar while the hero flies | 2, 9 |
| 1973 | the same, half as large and slower. Clank does not see them | 10 |
| 224, 228 | ammo (5 rockets) and health (10) for the fighter jet. It flies to a ship within 40. The two are at the same places and take turns | 13 |
| 845 | traffic (`follow_smooth_path`): flies along a path and can be shot down on Kerwan and Gaspar | 3 |
| 530 | the crashed ship | 0 |
| 1451, 1899 | pad where Clank becomes Giant Clank: Triangle. On Quartu also back; on the second Veldin once | 15, 18 |

## Creatures and the rest

- **Horny Toad** (749, both visits to Veldin): wanders, chases the hero or a Decoy in its area, bites, and goes home
  when nobody is left. Any hit kills it. The Suck Cannon takes it, and the Taunter calls it.
- **Amoeboids** (572 large, 865 medium, 866 small; Novalis, Rilgar, Pokitaru): a hit turns one into two of the next
  smaller size, taken from its group; one that starts in a pool is gone at the first hit. They also hunt Extermibots.
  The Suck Cannon takes only small ones.
- **Smoke and fire** (760) needs a controller (809) in the same level: Veldin, Novalis, Oltanis.
- **White flower** (1819, Aridia) breaks, gives bolts and leaves its stalk.
- **Vendor machine** (11, every level but the first Veldin): opens when the hero comes within 16, and shuts when they
  are 18 away. Triangle in front of it opens the menu, for Ratchet only. [ui.md](ui.md) has the menu.

## Sound boxes

Boxes of a level (`SoundUpdater`) make sounds, set an echo or change the music. All seven types, and which level has
which, are in [audio.md](audio.md#banks-voices-of-the-chip-volumes).

## Differences between the versions

Small ones are marked in the C with `VERSION_...`. NTSC-U and PAL v1.00: the pad of Giant Clank sets no checkpoint on
Quartu and takes no moby away. NTSC-U, PAL v1.00 and NTSC-J: the textured plane of Umbris uses the grid of the ocean.
