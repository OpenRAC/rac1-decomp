# Veldin, at the end of the game

Level 18, where the game started, now with the Deplanetizer over it. This page is for the way to the last fight and the
scenes. The fight itself is in [veldin2_drek.md](veldin2_drek.md).

| File in `src/overlays/l18_veldin2/` | What is in it |
|---|---|
| `drek_boss_fight.c` | the robot of Drek, the pieces of its arenas, the barriers, the pools |
| `rockets_and_platforms.c` | what the robot fights with, the locks, the platforms, the cameras of the fight, scenery |
| `deplanetizer_and_gadgebots.c` | the effects of the scenes, the links of the arena pieces, the Gadgebots |
| `rocket_tank.c` | the rocket tanks, the gun of the Deplanetizer |
| `bone_glow_quads.c`, `flagged_pvar_word.c`, `save_serialize.c` | one small function each |

Where facts come from: **(code)** read from the C, and so is all without a tag; **(data)** read from the placed mobys of
PAL v2.00; **(assumed)** a guess that fits. **(tested)** seen in the [running game](testing_in_game.md).

Times are in [ticks](README.md#words). Lengths are in metres. `#870` is the number of a
placed moby.

| Class | Object | Update | Placed |
|---|---|---|---|
| 41 | rocket of the rocket tank | `rocket_tank_rocket_update` | made by code |
| 1392 | barrier behind a Trespasser pad | `trespasser_barrier_update` | 2 |
| 1402 | pool of the Hydrodisplacer | `water_pool_update_l18` | 3 |
| 1432 | the surface of the water round the pillars in a pool, hidden | `inert_moby_update` | 13 |
| 1434, 1435 | the gun of the Deplanetizer | `deplanetizer_gun_update` | 1, 2 |
| 1568 | a part of the gun | `deplanetizer_gun_part_update` | 1 |
| 1454 | rocket tank | `rocket_tank_update` | 3 |
| 1563 | effects of all scenes | `scene_effects_update` | 1 |
| 1799 | trail behind an actor of the scenes | `cutscene_joint_trail_update` | 1 |
| 885 to 936 | scenery that Giant Clank breaks | `destructible_scenery_update` | groups 24 and 26 |

The other classes belong to the fight and are listed there. Enemies and gadgets that other levels have too are not on
this page.

## The way to the fight

**Pools (1402).** The Hydrodisplacer lets their water out or in, at up to 4 m/s. Places and heights are
(data).

| Pool | Place | Full | Empty |
|---|---|---|---|
| #872 | (426, 745) | 88 | 79.25 |
| #873 | (580, 752) | 103.5 | 91.5 |
| #874 | (465, 724) | 101.5 | the same |

#872 starts full (data). All mobys in the group of a pool go up and down with it. In PAL v2.00 and in
Japan the water also lifts a hero who swims in it.

**Barriers (1392).** Two of them, at (404, 767, 85) and (498, 745, 101) (data). Each belongs to a Trespasser pad, and is
gone when that is solved. BUG: it should fade, but a barrier that fades is not drawn.

**Rocket tanks (1454).** Three, near (314, 790), (376, 785) and (485, 803), each going to and fro between two points
about 10 m apart (data). A tank has 6 health.

| State | Name | |
|---|---|---|
| 0 | `TANK_STARTS` | makes its two tracks (mobys 331) |
| 1 | `TANK_DRIVES` | 4 m/s; 1 m/s while it has to turn by more than 15 degrees |
| 2 | `TANK_FIRES` | drives on and fires |

It sees the hero or a decoy from 30 m. The hero within 10 m comes before a decoy. It fires a rocket from each barrel in
turn, at frames 4 and 10 of its animation, at 20 m/s. Rockets fly straight on, but home when the hero is within 10 m. It
starts to aim 10 m in front of itself and gets to 30 m while it fires, and the turret goes 5 degrees to and fro. A
rocket lives 240 ticks. A destroyed tank does not come back.

**Scenery (885 and others).** Only a hit of Giant Clank (his punch or his charged blast) breaks it, and then the whole group. The tall pieces
(892) burst into fire; the others fly away and explode where they land.

**The way to the reflector dish.** The red lock #210 at (419, 745, 79) works a door (moby 1021) (data). It has the same
code as the red lock of the fight ([veldin2_drek.md](veldin2_drek.md)). `help_records` is read with the wrong number for
its help (BUG).

## Scenes

Scenes of the level by number (`CutsceneState.scene`). The robot starts all of them (`enum BossScene`).

| Scene | When | Effects of `scene_effects_update` |
|---|---|---|
| 0 | before the fight of Giant Clank | the seat lamps of the robot |
| 1 | after it | lamps; one actor fires a beam like that of the Morph-o-Ray, ticks 446 to 502 |
| 2 | the hero lands in the third arena | lamps |
| 3 | the robot is beaten | lamps; at tick 586 a ring of 32 sparks |
| 4 | the last lock is slammed | the shot of the gun; then five actors fly with trails, and four of them explode |
| 5 | after scene 4 | a trail, ticks 138 to 264 |
| 7 | the time at the red lock is over | the shot of the gun, about four times as fast |

**The shot** is three effects, one after the other: a glow in the mouth of the gun, a beam that grows to
200 m, down in scene 7 and up in scene 4 (the gun is upside down then; the same length goes the other way through the gun), and a flash that fills the screen.

| | Scene 4 | Scene 7 |
|---|---|---|
| glow | ticks 60 to 200 | 10 to 100 |
| beam | 190 to 365 | 70 to 100 |
| flash | from 355, full at 365, to 380 | from 80, full at 90 |

BUG: scene 7 works out how far an effect is in frames, as if they were ticks. At 50 Hz each effect starts below 0
and ends too soon: the beam begins at -80 m, the wrong way, and gets to 80 m and not 200, the glow gets to 204 and not
255, and the flash is full in frame 90 and not 75.

**The gun (1434, 1435, 1568).** Four mobys. When the robot is beaten the gun is turned upside down, once, while it is
hidden in scene 3. If the level starts after that, 1434 and 1435 are turned in the first five frames; 1568 is not.

## What is odd

- `keep_game_in_buffer_once` keeps the game in a buffer for the menu. The update of moby class 1750 calls it,
  once, at the first update of the level.
- `set_weapon_radius_from_hero_distance` has nothing to do with an effect. It makes the robot's radius for
  weapons half its distance to the hero, so that weapons with a short range reach it too.
- `inert_moby_update` does nothing, as the 13 hidden mobys (1432) are only there for their collision: each is a quarter of
  a flat ring. Four make the water round a pillar. Without that collision the hero falls to the bottom of the pool (tested).
