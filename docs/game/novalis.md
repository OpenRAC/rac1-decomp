# Novalis (level 1)

The first level after the training on Veldin. The files:

- `src/overlays/l01_novalis/elevator_and_birdbot.c`: birdbots, peckbots, ships, the current, the doors with cranks,
  water lilies, falling rocks and platforms.
- `src/overlays/l01_novalis/rocks_and_sandmouse.c`: what can be broken, the ship of Agnogg, the pools, the plants, the
  help messages and the effects of the scenes.
- `spark_particles.c`, `vu0_wave_vertices.c` and `range_centered_on_value.c` in the same folder: small helpers for
  bubbles, water waves and a range of numbers.

Variables that several files use are in `include/pvars/novalis.h`, the others are in the C files. Names of missions and
objects are those of the game or of this project.

Where facts come from: **(code)** read from the C, and so is all without a tag; **(data)** read from the placed mobys of
PAL v2.00; **(assumed)** a guess that fits. Nothing was tested in a running game.

Times are in [ticks](README.md#words); distances are metres of the game (assumed). A cuboid is an
unseen box in the level that the code asks "is the hero in it". A moby is any object. A number with # is the place of a
moby in the list of the level.

## Missions (data)

| Mission | In the list | Done |
|---|---|---|
| Find a new ship | from the start | when the player has the coordinates of Kerwan (level 3) |
| Explore the waterworks | from the start | when the hero has met the mechanic (map point 3 changed) |
| Buy the Infobot from the mechanic | after that | when the player has the coordinates of Aridia (level 2) |

The first one ends in the way described under [Ship of Agnogg](#ship-of-agnogg-730-790). The code of the mechanic is not
in these files.

## Objects

| Class | Object | Update | Placed (data) |
|---|---|---|---|
| 27 | spark emitter | `spark_particle_emitter_update` | 10 |
| 459 | birdbot | `birdbot_update` | 25 |
| 577 | peckbot | `peckbot_update` | 68 |
| 613 | water current | `water_current_update` | 4 |
| 641 | cave door | `cave_door_update` | 1 |
| 660 | fighter ship | `fighter_jet_update` | 10 |
| 665 | door half | `door_half_update` | 4 |
| 666 | ship that drops birdbots | `stationary_ship_update` | 2 |
| 678, 761, 1225 | water layers: plain, rippling, pulsing | `bounded_scroll_layers_update` and two others | 1 each |
| 686 | explosive shot | `explosive_projectile_update` (shared) | made by code |
| 688 | jet that shoots at the ground | `bomber_jet_update` | 2 |
| 695 | water lily | `water_lily_update` | 9 |
| 700 | emitter of falling pieces | `falling_debris_emitter_update` | 6 |
| 701 | falling rock | `falling_rock_update` | 3 |
| 703, 715 | platform that goes up and down | `piston_platform_update` | 2, 5 |
| 704 | rock formation | `rock_formation_update` | 3 |
| 705 | fan | `fan_update` | 5 |
| 709 to 711 | pieces of a bridge | `bridge_piece_update` | 1 each |
| 722 | shot of a birdbot | `birdbot_projectile_update` | made by code |
| 729 | wall of a cave | `destroyable_cave_wall_update` | 1 |
| 730, 790 | ship of Agnogg: front, and the part that leads | `agnogg_ship_update` | 1 each |
| 746 | bridge half | `bridge_half_update` | 2 |
| 751 | pools | `pool_tiles_and_effects_update` | 1 |
| 754, 1042 | green mushroom, its underside | `green_mushroom_update` | 12 each |
| 768, 769 | sliding door halves | `sliding_door_half_update_l01` | 4 each |
| 778, 779 | pipe, broken pipe | `pipe_update_l01`, `broken_pipe_update` | 1, made by code |
| 787 | drop from a ceiling | `pool_drop_update` | made by code |
| 815 | beehive | `beehive_update` | 6 |
| 1341 | help messages | `HelpHintDirectorUpdate` | 1 |
| 1510 | burning piece | `burning_piece_update` | made by code |
| 1546 | effects of the scenes | `level01_cutscene_effects_update` | 1 |
| 1813 | tall shroom | `tall_shroom_update` | 4 |
| 1848 | glass that mirrors the world | `glass_update` | 1 |

Some function names are older than what is known now: `fighter_jet_update` moves a fighter ship,
`stationary_ship_update` moves the ship that drops birdbots, `spawn_explosive_shot` makes the explosive shot (686), and
`falling_debris_emitter_update` lets pieces fall. `call_through_wrapper` deletes nothing in the functions that draw the
water layers: it gets the vector unit ready.

## Birdbot (459)

It has 2 health. States (`BIRDBOT_*`):

| State | What it does | Goes on when |
|---|---|---|
| HIDES | waits; not drawn if it starts more than 0.5 metres above the ground | the hero is within its wake range (30) or its cuboid, or a ship drops it |
| STANDS | turns to its target | it sees the target: shoots, or takes off |
| SHOOTS, RESTS | four shots (722) of 24 metres a second, then a rest | the shots are over |
| TAKES_OFF, FLIES, LANDS | goes to another point of its path at 7.75 metres a second | it is there |
| KNOCKED | a hit threw it | it flies back to its point when that is more than 0.25 metres away, else it stands |
| DIES | flies through the air and breaks into four pieces (1736 to 1738 and 1770) when it touches something | |

It sees 13 or 17 metres far (data), and twice as far for 600 ticks after a hit. A shot does 1 damage. Three birdbots
(#325 to #327) guard the ship of Agnogg and wake up in its cuboid, 42 (data).

## Peckbot (577)

A small robot with 1 health that hunts in groups. It stands, or hovers 6 metres above the ground. A standing one notices
the target within 16 metres (NOTICES), and tells its group when it is within 12. A hovering one comes down and does not
need to notice first. Then it runs at the target in a zigzag of 30 degrees (CHASES) and pecks for 1 damage. For 240
ticks after a Taunter called it, it sees 24 metres. It goes home when the target is far away. It flies up out of water
and when it is stuck. The states 8, 10, 11 and 13 have code, but nothing starts them.

## Ships

**Fighter ships (660)** follow a path with a spark emitter (27) as the fire of the engine. They only look far away: with
20 to 200 metres to the camera they get smaller, down to half, and slower. They fade out between a height of 125 and
175. One that is shot down gives a skill point.

**Jets (688)** look far away in the same way and give the same skill point. #694 flies round all the time and shoots at
four cuboids. #695 does so once, in a scene of 510 ticks when the hero comes near; at the end it wakes three birdbots. A
shot (686) starts the emitters (700) near the place where it lands, so pieces fall from the ceiling. Three rocks (701)
fall by 20 metres when the hero comes near, one behind the other, and stay there.

**The ship that drops birdbots (666)** waits until the hero is in cuboid 27, then flies its path with #309, #311 and
#312 on it (data) and drops them one after the other. A camera follows for 7 seconds. The other ship of this class is
scenery.

## Ship of Agnogg (730, 790)

Two mobys run the same function. 790 leads; 730 is only the front. Class 731 has the function too, but none is placed.

1. The hero comes into cuboid 42. The ship comes down from 30 metres above, at 5 a second, while a camera (#860) looks
   at it for 420 ticks. Scene 5 is not a part of this: it plays once, as soon as the player can move on the first visit.
2. When the birdbots #325 to #327 are gone, scene 3, movie 3 and scene 4 follow.
3. The player gets the coordinates of Kerwan, and the first mission is done.
4. The two halves of a bridge (746) come down in 2 seconds, with the camera on them. A checkpoint is set and the game
   is saved.

What the scenes need besides animations (1546), with times in ticks:

- Scenes 1 to 4: sparks on the Infobot, in scene 2 only until 148.
- Scene 1: a splash from 472 to 537.
- Scene 4: fire at six places of the ship from 850 to 1160.
- Scene 5: a ship with a trail for 2 seconds, and two explosions at 118.

With the cheat for big heads the mayor gets one in the scenes. Burning pieces (1510) do not belong to the scenes: one
flies off each ship (660, 688) that is shot down.

## Doors, cranks and platforms

The cave door (641) turns up to 75.75 degrees with Bolt Crank #297. The four door halves (665) move with cranks #296 and
#297. The sliding doors (768, 769) open by themselves within 5 metres. The platforms (703, 715) go up and down all the
time and wait 120 ticks at each end; 703 moves about 4 metres and 715 2 or 4.

## What can be broken

| Object | By | Leaves |
|---|---|---|
| rock formation (704) | any hit with damage | 200 puffs of dust, 40 rocks |
| wall of a cave (729) | only an explosion | 500 puffs, 100 rocks; stays open |
| bridge pieces (709 to 711) | only the explosive shot (686) | |
| pipe (778) | any hit with damage | a broken pipe with smoke (779) |
| green mushroom, tall shroom | any hit with damage | pieces 1815 to 1817 |

The beehive (815) can bring back the mobys of a group, but all six have no group (data), so they do nothing.

## Water

The pools (751) are 21 tiles in 7 groups. A group is drawn when the camera is in its cuboid, with small waves at random
places. Two of the groups are caves where drops (787) fall from the ceiling every 300 to 1200 frames, and one group has
bubbles. The other water in the level is layers of a texture that scrolls (`ScrollLayer`). The current (613) pulls the
hero along while they swim. A fan (705) sends a hit without damage to what is within 1.2 metres of it.

## Help messages (1341)

How to rise in the water after the hero drowned; what to do with the coordinates of one or two planets; the map; looking
around; Bolt Cranks, after the hero let go of one three or six times; diving, after 240 and 360 ticks at the top of the
water in two places; Nanotech. `usage_stats` and `help_records` remember how often each move was used and each message
was shown.

## Bugs that are kept

- `spark_particle_emitter_update`: one limit of the random place uses the wrong axis, and the angles of all three axes
  start from the first.
- `bomber_jet_update`: when it looks for a target it can see, it stops at the first hidden one.
- `rock_formation_update` and `destroyable_cave_wall_update`: the box where the dust starts is scaled where it should be
  turned.
