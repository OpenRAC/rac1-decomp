# Quartu (level 15)

The robot factory. Outside, Giant Clank fights the Ultra-Mechs; inside are the coolant system under water and the secure
area, where the Hologuise is needed. The files, all in `src/overlays/l15_quartu`:

- `gates_helicopters_ultramechs.c`: gates and doors, the things and enemies that Giant Clank breaks, conveyor belts,
  poison vessels, the Bolt Grabber, the end of the secure area and the slot for the Codebot.
- `scientist_and_hint_triggers.c`: the scientist, who starts and ends the fight, the help messages, and the camera of
  the fight.
- `moby_follow_camera.c`, `moby_sphere_collision.c`, `mission_moby_update.c`: small helpers for that camera, for the
  helicopters, and for the light in two scenes.

Other enemies of the level are in `src/overlays/shared` ([shared_enemies.md](shared_enemies.md)): sentrybots (44), plasmabots (28), spiderbots (123), chompers
(193), and the pad that makes Giant Clank (1451, `electric_water.c`).

Where facts come from: **(code)** read from the C, and so is all without a tag; **(data)** read from the placed mobys of
PAL v2.00; **(assumed)** a guess that fits. Nothing was tested in a running game.

Times are in [ticks](README.md#words); distances are metres of the game (assumed). A cuboid is an
unseen box in the level that the code asks "is the hero in it". A moby is any object. A number with # is the place of a
moby in the list of the level.

## Missions (data)

| Mission | In the list | Done |
|---|---|---|
| Find out more about the Ultra-Mech | from the start | when the hero has talked to the scientist |
| Destroy the Ultra-Mechs | after that | when the player has the coordinates of Kalebo III (level 16) |
| Explore the coolant system | from the start | when the player has the Bolt Grabber |
| Infiltrate the secure area | when the hero was in cuboid 58 | when the player has the coordinates of the Fleet (level 17): the scenes 3 and 4 and a film start there, and they come after them |

## Objects

| Class | Object | Update | Placed (data) |
|---|---|---|---|
| 67 | gate that slides | `sliding_gate_update_l15` | 8 halves |
| 92 | gate that goes up or down | `vertical_gate_update` | 4 |
| 93 | door that swings | `swinging_door_update` | 12 halves |
| 148, 255 | tower with tanks, storage tank | `radial_exploding_prop_update` | 7, 4 |
| 154 | row of three storage tanks | `exploding_prop_update` | 7 |
| 221 | construction arm | `construction_arm_update` | 24 |
| 233 | helicopter | `helicopter_update` | 28 |
| 491 | Ultra-Mech | `ultramech_unlimited_update` | 15 |
| 937 | part of a swinging door that turns | `door_part_update` | 48 |
| 1250 | conveyor belt | `conveyor_belt_update` | 18 |
| 1257 | poison vessel | `poison_vessel_update` | made by code |
| 1388 | Bolt Grabber | `bolt_grabber_update` | 1 |
| 1394 | what makes the vessels | `poison_vessel_spawner_update` | 2 |
| 1419 | end of the secure area | `secure_area_end_update` | 1 |
| 1425 | bubble emitter | `bubble_emitter_update` | 6 |
| 1430 | slot for the Codebot | `codebot_slot_update` | 1 |
| 1446 | Ultra-Mech scientist | `ultramech_scientist_update` | 1 |
| 1469 | help messages | `help_hints_update_l15` | 1 |
| 1560 | sparks around the Infobot | `infobot_sparks_update_l15` | 1 |

## The fight of Giant Clank

1. Ratchet talks to the scientist. The first mission is done. The enemies and crates of that mission
   (10 plasmabots, 23 chompers, 3 crates) go away, so the way to the pad is free.
2. On the pad Ratchet becomes Giant Clank (`Hero.vehicle_mode` is `HERO_AS_GIANT_CLANK`). The big gate (92, #190) goes
   down for Giant Clank only, and shuts behind them.
3. The enemies come in waves. Each helicopter and Ultra-Mech has a group number (`after_group`) and comes when that
   group is dead. The first ones wait for the hero in a cuboid or within sight.
4. When the groups 21 and 54 are dead, 2 seconds pass. Then the hero is Ratchet again, the player gets the coordinates
   of Kalebo III and the mission is done. Scene 1 and movie 16 play. When scene 2 starts, the game is saved.

When Giant Clank turns back before that, dead enemies are set up anew and their save bits are taken back, so the fight
starts again. After it the big gate stays down, and what was broken stays broken.

A hit has a bit, `HIT_FROM_GIANT_CLANK`, that only his punch and his charged blast have. The things to break need that bit. An Ultra-Mech
drops hits of the hero without it, but takes some hits of others.

### Helicopter (233)

3 health. A Blarg Commander sits in it, and is thrown out when it breaks. States (`HELI_*`):

| State | What it does | Goes on when |
|---|---|---|
| STARTS | sets it up at the start of its path, hidden | at once |
| HIDDEN | not there | its wave comes |
| FLIES_IN | flies along its entry path | it is at the end or over the area of the fight |
| TO_AREA | flies to the area, when it has no path | it is there |
| WAITS | hovers | a target is within 60 metres |
| FIGHTS | keeps 10 or 15 metres from the target, stays away from others within 10, and fires | the target is gone |
| RECOILS | leans back from a hit for a second | then the state before |
| BREAKS, DEAD | explodes; hidden until the fight starts anew | |

It fires a spark (848), which follows the nearest target by itself for up to 240 ticks. The gun points at the spark, and
a beam goes from the helicopter to it. It fires no other one while that flies. BUG (kept): in TO_AREA the search for the
nearest corner of the area never stores the distance, so it takes the last corner.

### Ultra-Mech (491)

12 health. States (`MECH_*`):

| State | What it does | Goes on when |
|---|---|---|
| STARTS, HIDDEN | as the helicopter | its wave comes and Giant Clank is in the area |
| FLIES_IN | comes down along its path with its jets on | it lands |
| STANDS | turns to its target for 15 ticks | walks, or fires |
| FIRES | 6 rockets | then PAUSES. Walks when the target is within 20 metres. A hit makes it jump |
| PAUSES | 3 seconds (data) | fires again, or jumps on when the target is within 8 metres |
| WALKS | goes to the target, or 10 metres from it when another one is nearer | within 12 metres: punches |
| PUNCHES | its hand hits in frames 17 to 24 of the animation | the target is away, or it jumps on |
| JUMPS | to the next point of a jump path, or to the other of its two paths | it lands |
| THROWN | a hit throws it; one that only fires stays where it is | it jumps to its other path, or stands when it has none |
| BREAKS, DEAD | falls apart into large pieces; hidden until the fight starts anew | |

Seven of the 15 do not walk or punch (`only_fires`), and nine have no jump paths (data). Giant Clank's missiles hurt it
but do not throw it.

BUGs (kept): the landing animation starts too late or not at all, because the time of the fall is worked out wrongly. A
rocket always starts level, because the height of its speed is limited to 0 from both sides; it turns up or down only as
it follows Giant Clank. While it walks it stops in
the shape of path 0 or 1, because the number of its side is used as the number of a path.

### Things to break (148, 255, 154)

They stand on the ground of the fight. A hit of Giant Clank makes each burst into 25 pieces and 20 bits of debris.

### Look camera

A camera entry of the level that never becomes the current one (`check_look_camera` always returns -1).
While the hero is Giant Clank and in its place, `update_moby_follow_camera` turns the normal camera to a target, faster
and faster for 200 ticks. When the player moves the stick it lets go. It starts again 260 ticks after the stick was let
go, or sooner if the view is within 30 degrees of the target.

## Gates and doors

| Gate | Opens |
|---|---|
| 67, #157 to #160 | for the hero in a cuboid; closes when hero and camera have left |
| 67, #156 and #161 | for good, when the underwater ring #864 is done |
| 67, #162 and #163 | for good, when the Codebot is in the slot #903 |
| 92, #187 and #189 | up, for the hero in a cuboid |
| 92, #188 | up and for good, when the sentrybot #146 is gone and no alarm runs |
| 92, #190 | the big gate of the fight |
| 93, all but one door | 35 degrees in 0.2 seconds, for the hero, the camera or any enemy |
| 93, #195 and #201 | with the Thruster Pack lock #862 |

Gates need 0.6 seconds, the big one a fifth of that. Four small parts (937) turn at each half of a swinging door while
it moves.

## In the factory

**Construction arms (221)** stand in three rings of eight (data). Only one of a ring works at a time. Any hit breaks
one, and it gives bolts.

**Conveyor belts (1250)** carry what stands on them with 2.5 metres a second. Two mobys (1394) drop a **poison vessel
(1257)** on two of them every 3.5 seconds. It rides on the belt. It explodes when it touches another moby, as the
hero, when the hero hits it, or when it reaches the ground with more than 9.8 metres a second. The explosion also hurts enemies.

**The secure area (1419).** Behind the gate #188 the hero comes into cuboid 39. When no alarm runs, scene 3, movie 17
and scene 4 play. Then the player gets the coordinates of the Fleet. In the scenes `draw_quartu_cutscene_messages` types
words on the screen, letter by letter.

**The slot for the Codebot (1430).** Ratchet comes within 3 metres and has the Codebot. A path camera starts, the hidden
mobys of group 8 appear, the Codebot goes into the slot, and the gate opens. When 10 of those mobys are gone the player
gets 15000 bolts, once.

**The Bolt Grabber (1388)** lies in the coolant system. Within 3 metres scene 5 plays, and then the player has it.

## Help messages (1469)

At the force field #184: that the Hologuise is needed, how to use it, and after standing there for 20 seconds the wave.
Others: the alarm of the sentrybots; to destroy sentrybots; the blast of Giant Clank, until it was used; the Hydro-Pack,
and that it helps against the jets under water.
