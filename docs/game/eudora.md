# Eudora's objects

Level 4. The files are in `src/overlays/l04_eudora/`:

| File | What is in it |
|---|---|
| `big_axebot.c` | butterflies, the Big Axebot, the circular saw robots, the Blarg troopers, the bridges, the platform boosters |
| `snow_plow_and_woodcut_bot.c` | the ships, platforms, woodcut bots, doors, the Suck Cannon, the lieutenant, the hints |
| `walker_rig_gait.c` | the leg rig of the woodcut bot |
| `polygon_edge_collision.c`, `polygon_segment_xy.c` | how a butterfly steers; the sky |
| `linker_remnant.c` | bytes that belong to no function |

Pvars that more than one file uses are in `include/pvars/eudora.h`, the leg rig is in `include/structs/leg_rig.h`, the
others are in the C files.

Where facts come from: **(code)** read from the C, and so is all without a tag; **(data)** read from the placed mobys,
cuboids and paths of PAL v2.00; **(assumed)** a guess that fits. Nothing was tested in a running game.

Times are in [ticks](README.md#words). Lengths are in metres, the unit of the game's
positions. The numbers of mobys, cuboids and paths are those of the level's own lists (data).

## The way through the level

There are two goals: the Suck Cannon and the lieutenant.

- Bolt cranks bring out bridges, lower platforms and move Swingshot targets (see [Bolt cranks](#bolt-cranks)).
- Two Trespasser locks open doors: lock 496 one pair of halves, lock 497 two pairs.
- **Suck Cannon** (moby 516): within 3 m scene 2 plays. The hero gets the weapon and a new checkpoint, and the game is
  saved. It is not there when the hero has it already.
- **Lieutenant** (moby 518): after the talk the Blarg station (level 6) is unlocked, the mission is done, and the game
  is saved. The hero stands 2 m in front of the lieutenant, who is gone. The last door opens during the talk.

The scenes 0 and 1 have an infobot with sparks (`SparksTriggerL04_Update`).

## Classes

| Class | Object | Update | Placed |
|---|---|---|---|
| 86 | middle of a butterfly swarm | `butterfly_swarm_update` | 3 |
| 217 | Big Axebot | `big_axebot_update` | 5 |
| 570 | its axe | `big_axebot_update` moves it | made by code |
| 340 | circular saw robot | `circular_saw_enemy_update` | 63 |
| 427 | Blarg trooper | `BlargTrooperUpdate` | 13 |
| 563 | woodcut bot | `woodcut_bot_update` | 17 |
| 1516 | wood chip | `wood_chip_update` | made by code |
| 466, 480, 485, 486, 488, 490, 493, 494, 495, 498, 555 | ships | `cargo_ship_update` | 4, 6, 3, 3, 2, 3, 3, 4, 6, 2, 2 |
| 484 | transport ship | `transport_ship_update` | 3 |
| 280 | bolt crank | shared code | 9 |
| 432, 1052 | half of a bridge | `eudora_bridge_update` | 4 |
| 434 | arm that lifts a platform | `platform_booster_update` | 3 |
| 584 | platform on it | `riding_platform_update` | 3 |
| 481 | floating platform | `FloatingPlatformUpdate` | 4 |
| 617 | moves a Swingshot target | `crank_path_mover_update` | 4 |
| 615 | Trespasser lock | shared code | 2 |
| 1101, 1102, 1531, 1532 | half of a door | `eudora_door_half_update` | 3, 3, 1, 1 |
| 1120 | Suck Cannon | `suck_cannon_update` | 1 |
| 1190 | lieutenant | `lieutenant_update` | 1 |
| 1343 | help hints | `help_hints_update_l04` | 1 |
| 642 | leaf | `leaf_update` | 1 |
| 1834 | pipe that breaks | `pipe_update_l04` | 12 |
| 1549 | sparks of the infobot | `SparksTriggerL04_Update` | 1 |

## Bolt cranks

How far a crank is turned is in its pvars (`CrankProgress`), and the things it moves look at that (data for the
numbers):

| Crank | Moves |
|---|---|
| 148, 149 | the bridges 231 to 234. Two halves come out; once out they stay |
| 146, 150, 154 | the platform boosters 235 to 237, which move the platforms 472 to 474 |
| 151 | the floating platforms 255 to 258. They hang 15 m too high until it is turned all the way |
| 152, 153 | four Swingshot targets, along the paths 50, 51, 61 and 62 |

A **platform booster** brings its platform down as the hero turns the crank, by 6.2 (data). When the hero lets go
before the end, or stands on the platform, it goes back by itself in 2 seconds and takes the crank with it. The first one
does not go when the hero stands on it (data).

## Big Axebot

Five, with 3 health (data). It stands until the hero is within 14 m, twice that for 240 ticks after a hit or a Taunter.
Within 4.5 m it swings its axe: 1 damage in the frames 17 to 20 of the animation, then 90 ticks pause. When the hero
comes into its cuboid, or it is hit or sees a Taunter, it runs along its path once, at 6 m/s,
and then stands there. A hit of the wrench
or of more than 1 damage makes it stagger, but not while the axe comes down, and for the next 70 ticks a hit only hurts.

Three states are in the code but cannot be reached: `AXEBOT_CHASES`, `AXEBOT_GOES_HOME` and `AXEBOT_TURNS_BACK`. Only
they lead to each other. With them it would run after the hero on the leg rig.

| State | Name | |
|---|---|---|
| 1, 2 | `AXEBOT_STANDS`, `AXEBOT_NOTICES` | |
| 4 | `AXEBOT_FOLLOWS_PATH` | |
| 7, 8, 10 | `AXEBOT_SWINGS`, `AXEBOT_STAGGERS`, `AXEBOT_DIES` | |

## Circular saw robots (340)

There are 63. One hit breaks one. It wanders around its home, or patrols a path and saws at the cuboids on it. When it
sees the hero within 16 m (data), it chases them at 3 m/s. One that is within 1.5 m of the hero attacks at once; of the
others only the closest one does. The rest keep on a ring of 4.5 to 5.5 m, and stay 3 m away from each other
(`compute_circular_saw_flock_steering`). The saw does 1 damage in the frames 15 to 44.

The Suck Cannon can take one: `SAW_IN_CANNON`, until its shot has flown.

| State | Name | |
|---|---|---|
| 1, 4, 5 | `SAW_WANDERS`, `SAW_PATROLS`, `SAW_WORKS` | no hero |
| 3, 7 | `SAW_CHASES`, `SAW_ATTACKS` | |
| 6, 9 | `SAW_IS_HIT`, `SAW_IN_CANNON` | |
| 2 | `SAW_IS_DROPPED` | only the ship of Novalis that drops robots sets it; it carries none of these |

## Blarg troopers (427)

Thirteen soldiers on the roofs, with 2 health. One keeps away from the hero: it goes to the point of its path that is
farthest from them. There it fires salvos of three shots, 10 m/s, at a target within 14 m, and only while it is in the
picture. When the target is within 2.5 m it swings the gun, which hits within 1 m for 1 damage. After a hit it runs
after the hero for 240 ticks, and changes to its other path. One, instance 185 in the
game's own message, lacks a path and is deleted at the start (tested).

| State | Name | |
|---|---|---|
| 1, 2, 3 | `TROOPER_STANDS`, `TROOPER_WALKS`, `TROOPER_RUNS` | walks when the hero is far |
| 5, 6, 7 | `TROOPER_AIMS`, `TROOPER_FIRES`, `TROOPER_STRIKES` | |
| 8, 10, 11 | `TROOPER_IS_HIT`, `TROOPER_IS_KNOCKED_DOWN`, `TROOPER_DIES` | |
| 4 | `TROOPER_IS_DROPPED` | as `SAW_IS_DROPPED` above |

## Woodcut bots (563)

Seventeen, with 2 health; seven of them saw wood until they see a target (data). It sees 10 m far, one of them 15
(data). Then it jumps once, runs after the target and swings its saw within 3 m: 1 damage in the frames 16 to 27. It
does not leave the area of its path; when the target is outside it goes home, or for 240 ticks after a hit waits at the
edge. After a hit it staggers and jumps away from the hero, at up to 6.7 m/s. It tries the angles 30, 45, 15, 60 and 0
degrees until one is free.

| State | Name | |
|---|---|---|
| 1, 3 | `WOODCUT_STANDS`, `WOODCUT_WORKS` | no target |
| 10, 5, 8 | `WOODCUT_TURNS`, `WOODCUT_CHASES`, `WOODCUT_SAWS` | |
| 4, 7, 6 | `WOODCUT_WAITS`, `WOODCUT_STOPS`, `WOODCUT_GOES_HOME` | |
| 9, 11 | `WOODCUT_STAGGERS`, `WOODCUT_DIES` | |

It walks on a **leg rig** (`walker_rig_gait.c`): a foot that stands on the ground stays where it is, and the body and
the leg joints move above it. The text `sizeof(w_2legData)` in the game is about this struct.

## Ships

All ships but the transport ship share one update function. They follow a path; what is different goes by class. Some
carry a load, which is a moby of its own.

- The two of class 488 stop at the trees (cuboids 22, 23, 24, 27 and 28, data) and saw for 300 ticks, then not again for
  600 ticks.
- Any hit of a weapon breaks one. The blast of the ball ships (485, 486) does 1 damage within 4 m, that of the tank ship
  (493) 2 within 6 m.
- It is gone for at least 600 ticks, and comes back when the camera looks away. The tenth ship shot down gives a skill
  point.
- The three transport ships (484) delete themselves at once.

## Doors

A half moves for one second and stays open. The upper ones go up at 1.3 m/s, the lower ones down at 2.05 (class 1102)
or 2.55 (class 1531, whose upper half is 1532). It watches a Trespasser lock, or the lieutenant for the last door. When
it was opened before, it opens at the start of the level.

## Butterflies (86)

Three swarms of five (data). The middle of a swarm flies a circle at 12 degrees per second, or goes along its path and
only moves on when a butterfly comes closer than 3 m. Each butterfly adds up what pulls it (`steer_swarm_member`): its
place near the middle, the others and the log ships, which it avoids, walls, and chance. The code also knows a leader
and an area, which these swarms do not have.

## Leaf (642)

The wind takes it from its place now and then, for 12 to 20 seconds. It bounces off the level and is then back, not
seen, until the next time.

BUG: while the leaf grows its size is negative for a moment.

## Help hints (1343)

One moby gives all hints of the level, each at its place (a row of `help_records`, `HELP_RECORD_...`):

| Hint | When |
|---|---|
| Glove of Doom | buy it, or use it, from the third try of the mission on |
| bolt crank | the hero let go of a crank too early for the third and the sixth time |
| Suck Cannon | once, when the hero has it |
| Trespasser | at the first lock: it is needed, and later how to use it |
| Invinco lock, map, wall kick, last weapon | each at its cuboid |

It also sets the special items 28 to 31, when the locks 496 and 497 and the cranks 148 and 149 are done. The map
shows four of its parts only after that (`map_filter_l04_*`).

BUG: the time since the Glove of Doom was used is read 20 rows too far in `item_usage`, so using it does not hold the
hint back.
