# Enemies and scenery that levels share

Enemies, their spawners and shots, and other objects whose code is used by more than one level. An enemy that only one
level has is in the page of that level, for example [quartu.md](quartu.md) or [gaspar.md](gaspar.md). The weapons of
the hero are in [weapons.md](weapons.md).

Where facts come from: **(code)** read from the C, which is what a line without a tag is; **(assumed)** a guess that
fits. **(tested)** seen in the [running game](testing_in_game.md).
Lengths are in game units, speeds in units a second. Times are in [ticks](README.md#words).

"Levels" in the tables below are those whose list of moby updates has the class (`config/overlays/names.tsv`). That
says that the code is there, not that one is placed there.

All files are in `src/overlays/shared/`:

| File | What |
|---|---|
| [helicopter_gunship_and_spawners.c](../../src/overlays/shared/helicopter_gunship_and_spawners.c) | Blarg helicopter and its spark, spawner with balls, statue, garage door, Fred, Qwark on Rilgar, a camera |
| [blarg_commander.c](../../src/overlays/shared/blarg_commander.c) | the pilot of a helicopter, shiny objects, the big head cheat |
| [spawner_and_chase_enemies.c](../../src/overlays/shared/spawner_and_chase_enemies.c) | seeker, chomper, spawner with eggs, shot of a turret |
| [elite_commando_and_armed_transport.c](../../src/overlays/shared/elite_commando_and_armed_transport.c) | Blarg elite commando, the transport that brings it, barrier of a grind rail |
| [space_commando_and_door_lock.c](../../src/overlays/shared/space_commando_and_door_lock.c) | Blarg space commando and its wave, the lock for Gadgebots, bits that break off |
| [scoutbot_and_paratrooper.c](../../src/overlays/shared/scoutbot_and_paratrooper.c) | Scoutbot, Blarg paratrooper and its fire bolt, shell of a turret, rain, snow and wind |
| [plasmabot.c](../../src/overlays/shared/plasmabot.c), [vendor_beam.c](../../src/overlays/shared/vendor_beam.c) | Plasmabot and its hatch, MineBot and its mine, electric beam |
| [sentrybot.c](../../src/overlays/shared/sentrybot.c) | Sentrybot and its alarm, seeking mines, force field, Spiderbot, rockets and blasts |
| [rocket_and_path_camera.c](../../src/overlays/shared/rocket_and_path_camera.c) | rocket of the ultramechs, lights of a big reward, gas vent, path camera |
| [draw_buffers_and_walker_gait.c](../../src/overlays/shared/draw_buffers_and_walker_gait.c) | how the big robot of Eudora walks, and the copy of the screen behind the menus |
| [move_control_and_clear_path.c](../../src/overlays/shared/move_control_and_clear_path.c), [moby_group_flags.c](../../src/overlays/shared/moby_group_flags.c), [rig_probe_setup.c](../../src/overlays/shared/rig_probe_setup.c) | helpers: ways past walls, groups, collision shapes |

## The enemies

| Class | Enemy | Update | Health | Levels |
|---|---|---|---|---|
| 28 | Plasmabot | `plasmabot_update` | 2 | Oltanis, Quartu |
| 44 | Sentrybot | `sentrybot_update` | 3 | Quartu, fleet |
| 52 | seeker | `seeker_update` | 3 | Gaspar, Kalebo III |
| 123 | Spiderbot | `spiderbot_update` | none | Quartu, fleet |
| 193 | chomper | `chomper_update_l09` | 1 | Gaspar, Quartu |
| 252 | Scoutbot | `scoutbot_update` | from the level | Batalia, Oltanis |
| 631 | Blarg helicopter | `blarg_helicopter_update` | 3 | Kerwan, Umbris |
| 638 | Blarg elite commando | `blarg_elite_commando_update` | 3 | Kalebo III, Veldin (second visit) |
| 1023 | Blarg paratrooper | `blarg_paratrooper_update` | 2 | Batalia, Gaspar |
| 1068 | Blarg space commando | `blarg_space_commando_update` | 2 | Blarg station, Orxon |
| 1356 | armed transport | `armed_transport_update` | 12 | Kalebo III, Veldin (second visit) |
| 1371 | Blarg commander, a pilot | `blarg_commander_update` | none | Hoven, Quartu |
| 455 | spawner with balls | `bomb_spawner_update` | from the level | Kerwan, Batalia, Oltanis |
| 1885 | spawner with eggs | `spawner_1885_update` | from the level | Gaspar, Gemlik |

## What most of them have in common

The vars of an enemy (`Moby.pvars`) are made of the same blocks. An enemy that has them starts with `MobyBlocks`, the
pointers through which other code finds them.

| Block | Header | What |
|---|---|---|
| `MobyTargetInfo` | [target_info.h](../../include/structs/target_info.h) | health, where to aim, how heavy it is, who calls it |
| `TargetLock` | [target_lock.h](../../include/structs/target_lock.h) | whom it fights. `result` is `LOCK_NONE` when it sees nobody |
| `Knockback` | [knockback.h](../../include/structs/knockback.h) | how a hit throws it |
| `ColorFade` | [color_fade.h](../../include/structs/color_fade.h) | the flash of a hit |
| `SuckRecord` | [suck_record.h](../../include/structs/suck_record.h) | the Suck Cannon can take it |
| `Manip`, `JointTurn` | [manipulator.h](../../include/structs/manipulator.h), [joint_turn.h](../../include/structs/joint_turn.h) | turns a joint, such as the head |

A frame goes like this:

1. A helper takes the hits (`MobyGetHitMessage`, `ComputeHitResponse`) and takes the damage from the health.
2. It looks for a target (`FindNearestEligibleMoby`): the hero, a Decoy and so on, within a range and within a
   *place*. A place is a path of the level that goes around it. The enemy sees nobody outside of it. The range only
   limits Decoys and chickens: the search finds the hero at any distance, and an enemy that shall not see that far
   tests the distance itself.
3. A `switch` over `Moby.state` moves it and plays its animations. The states have names (`PLASMABOT_*`, `SEEKER_*`).
4. When it dies: `SetDeathBits` writes that in the save data and drops the bolts, pieces fly (`SpawnBreakFragment`),
   and `DeleteMoby` ends it.

- A Taunter writes itself into `MobyTargetInfo.taunter`. Most enemies then see further for 3 to 4 seconds.
- A group (`Moby.group`) is a list of moby numbers of the level. The last entry has its top bit set. Enemies of a
  group warn each other, or take turns.
- A Morph-o-Ray deletes what it turns into a chicken. Where `MobyTargetInfo.morph` is 1 it writes 2 there instead, and
  the enemy goes by itself (helicopter, paratrooper).

## Robots

**Plasmabot (28).** Waits in a hatch (250) or at the start of its path until it sees a target.

- It jumps out, flies along the path, and turns to the target. Its head and its gun turn 70 degrees to each side.
- One frame in four, when less than two of its group are at it, it raises the gun. Then it sweeps a plasma beam from
  one side of the target to the other: 1 damage. After that its whole group waits.
- It does not fire across the edge of its place. When the target is gone it flies home.
- A strong hit (flag 0x800000) lets it burst at once; it throws a piece that burns.
- The beam needs one of three slots of the level (`register_beam_slot` in
  [follow_camera.c](../../src/overlays/shared/follow_camera.c)). `beam_slots_update` draws them.
- Some are only there while the hero is Giant Clank.

**Sentrybot (44).** The guard of Quartu and the fleet.

- It walks along a path, stands at each point, and looks at others. When it sees the hero it warns every Sentrybot of
  its group that can see it, runs to an alarm that is not on yet, or shoots with one arm after the other.
- It knows of the hero for 5 seconds after that, or 3 without a group. Without them it looks along its path, and then
  goes home.
- The hero as Hologuise is no enemy, unless it knew them already. When they do the gesture, it salutes and turns its
  force fields off. A Decoy fools it.
- The wrench always throws it, whatever else the hit would do. The colour of its lights, and of the hero's Hologuise,
  beats faster the more it knows: 170, 90 or 50 ticks.

**Its alarm (408)** makes the screen red and sounds for 180 ticks. One kind sends seeking mines while the hero is
within 16 and in sight. **A seeking mine (77)** rises for a second, floats after the hero for four, and explodes for 1
damage.

**Force field (78).** Ends when a Sentrybot turns it off, when its linked force field ends, or when its mission is
done. It fades in a second and stays off after the hero dies, when the mission allows that.

**Spiderbot (123).** Walks on a circle, on a half circle there and back, or straight. Its beam is 12 long, along its own up axis, and does 1
damage. Nothing hurts it.

**Scoutbot (252).** Roams within 3 of its home, 4 above the ground, and sees what is within 14 of its home. It follows
a target until it is 3 away, sounds an alarm, turns its lamp red, and fires; when the target is still there that does
1 damage. Any hit that counts kills it. It goes home when the target is more than 15 away from there. The Suck Cannon
can take it.

**Seeker (52).** Hovers and looks 12 far, or anywhere after an alarm of its group or a Taunter. Within 6 of the target
it lights a fuse; 180 ticks later it blows up, wherever it is. A hit that does not kill it lights the fuse too.

**MineBot.** Its update is in the files of Oltanis and Kalebo III; only helpers are shared. The MineBot flies along a
path with a **mine (933)** in front of it. When it lets go, the mine stays, turns and glows. A hit or the hero makes
it explode. A mine that the level placed comes back when nobody looks at it.

## The Blargs

**Helicopter (631).** Flies in when the hero comes, then goes along its route at the hero's side.

- Its guns fire sparks (848). A spark flies over the ground after the hero, and an arc goes to it from the guns. What
  the arc touches takes 2 damage.
- When the hero gets further it goes over to its second route. With a Taunter it looks 80 far, not 40.
- Destroyed, it breaks into three pieces and its rider falls out.
- The helicopters of Hoven and Quartu are other classes; **the commander (1371)** is their pilot. The pilot has no
  states to fight in, is thrown out when the helicopter goes, and bursts where it lands.

**Space commando (1068).** Fires waves of light: 16 points that spread out over the ground. A wave hurts where it is
still whole, and stops at walls. A target that is near gets a blow. A Taunter makes it leave its post.

**Paratrooper (1023).** Patrols until it sees a target, then jumps between two points and fires bolts (1292). Each
bolt of a row goes further than the last, so they come nearer along the ground. After some jumps it rests. The wrench
always throws it.

**Elite commando (638).** Hovers with a jet pack. It flies between the points of its path and fires seven rockets (49)
at a time, for 1 damage each. A hit makes its whole group see the hero from anywhere for 5 to 6 seconds. Ten killed on
Veldin with only the wrench give a skill point.

**Armed transport (1356).** Waits hidden until the hero comes to a place. It flies in, lets up to four elite commandos
out one by one, and flies out or stays to fire rockets (50). For Giant Clank those do 2 damage within 2; else only
their explosion hurts. When it is destroyed, those still in it die too.

## Others that chase or spawn

**Chomper (193).** Waits at home and runs after a target in curves, left and right. It bites for 1. It notices the
hero anywhere within 40, if they are less than 8 higher or lower. When the target is too far from its home, or cannot
be reached, it goes back. Fire and lightning (Pyrocitor, Tesla Claw) do 1 damage, which kills it.

**The two spawners** throw something that bounces, and an enemy comes out where it lies still.

| | 455, with balls (545) | 1885, with eggs |
|---|---|---|
| Wakes | hero within `wake_range` once; then it throws while they are near or in a volume (`wakes_by`) | when it has a target; it sees the hero at any distance |
| Throws while | less than `max_count` live | less than `max_count` live |
| Where to | one of its places, or near the hero | one of its places, 3 or more toward the target, or near |

The enemies are placed in the level and start as dead ones (`children`, or the group of the spawner). The spawner
brings one back to life with some of its own bolts, so destroying it early does not lose any. What flies for 500 ticks
without lying still goes without an enemy.

## Helpers for walkers and groups

- `MoveCtl_Init` fills in a `MobyWalk` ([moby_motion.h](../../include/structs/moby_motion.h)), which `MobySteerToward`
  uses.
- `follow_path` finds the way past walls. The walls are paths. A second path has points to go to, 32 at most; a bit
  mask says which points see each other, and it searches from the target back to the walker.
- `set_group_command` writes a number into `Moby.command` of a whole group; what it means is up to the class.
- The walker of Eudora picks its next step when a foot comes down: it steps up or down when the ground at the next
  foot is different by three quarters of its step height or more. See
  [walker_rig.h](../../include/structs/walker_rig.h).

## Scenery

| Class | What | Levels |
|---|---|---|
| 1224 | electric beam across a way. On and off for set times | Oltanis, Quartu, fleet |
| 1302 | lock that opens a door, a bridge or a gun when enough Gadgebots are there | Blarg station, Orxon |
| 1378 | gas vent that carries the hero up: a box 10 wide and 8 high | Orxon, fleet |
| 1400 | rain, or snow on Hoven, around the camera; none under a roof | Batalia, Hoven, Oltanis |
| 1443 | barrier of a grind rail; off while all buttons of its group are pressed | Kalebo III |
| 1629 | rain in a ring around a place | Batalia, Oltanis |
| 648 | sparks out of a wall | Batalia, Orxon |
| 196, 197, 1958 | halves of a sliding door, under water too | 196 Quartu, 197 both, 1958 fleet |

A path camera (`CAMERA_ID_PATH`) starts when the hero comes to its place, or when code asks for it. It flies along one
path and looks along another one or at a moby. A point of the path can set a field of view.

## Bugs of the game

What the code does is certain, also in the data of the levels where it needs them. Only for `walker_update_gait` is it a
guess that it is a mistake. The code is kept as it is. The comment at each function says more.

| Where | What |
|---|---|
| `update_plasmabot_visual_effects`, `giant_clank_charged_blast_update` | three flames, or twelve, follow a place in the vars that is something else |
| `electric_beam_update` | the beam hurts while it is off |
| `find_sentrybot_attention_target` | looks from one metre higher for each moby that it tests |
| `force_field_update` | ends one frame after it has faded |
| `draw_alarm_flash` | green and blue are only 0 or 1 |
| `blarg_space_commando_update` | does not brake where it walks |
| `spawn_space_commando_wave_sparks` | sparks are at the points of the wave, not between them |
| `falling_spinning_moby_update` | turns twice in a frame |
| `turret_shell_update` | the smoke of the shell goes sideways |
| `directional_spark_emitter_update` | with the defaults, x is pushed twice and z not at all |
| `scoutbot_update` | one with no ground under it stays in the state in which it goes home |
| `spawner_1885_update` | `safe_cuboid` is never looked at, and switches off the test with the path |
| `spawner_egg_update`, `spawner_ball_update` | the balls and eggs hardly turn: the speed goes into the angles |
| `chomper_update_l09` | a hit throws the chomper away from a place that is not set yet |
| `bomb_spawner_update` | the choice of a landing place by distance always takes the first |
| `blarg_helicopter_update` | without a second exit path it reads path -1 |
| `sentrybot_update` | `hide_volume[0]` is never looked at; empty `wake_mobys` read moby -1 |
| `underwater_door_update` | a door with trigger -1 waits for moby -1 |
| `rocket_819_update` | the push up goes to the speed of the rocket |
| `walker_update_gait` | leg 0 where leg 1 is meant, in half of the places |

## Not known

- What class 635 is, which Sentrybots like to look at. No level has the class (data), so it was cut.
- What makes the falling pieces 1221 and 1222 (`falling_moby_update`: Kerwan, Umbris, Hoven, Quartu). 1221 is a dark
  rod with a yellow band, 1222 a ring with two blades (data: the models). They look like parts of a machine that was
  cut (assumed).
- The bits 0x2 and 0x100000 in the flags of some hits. Rockets and shots that hurt the hero send 0x2, and no code was
  found that asks for it. 0x100000 is asked for in `HIT_HURTS_ENEMIES`, and no code was found that sends it.
