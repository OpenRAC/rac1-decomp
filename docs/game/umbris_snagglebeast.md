# The Snagglebeast and what stands around it

The boss of Umbris (level 7), and four objects around it: two mines, the pillars of the arena and a turret.
Code: `src/overlays/l07_umbris/snagglebeast.c`. The bridges, the projectiles and the light are in `taxi_platform.c`
(see [umbris.md](umbris.md)), the shield is in `snagglebeast_sphere_draw.c`. The pvars and the states are in
`include/pvars/snagglebeast.h`, those of the mines and the bridges in `include/pvars/umbris.h`.

Where facts come from: **(code)** read from the C; **(data)** read from the placed mobys of PAL v2.00; **(assumed)** a
guess that fits. **(tested)** seen in the [running game](testing_in_game.md).

| Object | Class | Update function | Placed |
|---|---|---|---|
| Snagglebeast | 1106 | `snagglebeast_update` | 1 |
| Homing mine | 1110 | `HomingMineUpdate` | 12 |
| Diving mine | 1112 | `diving_mine_update` | 31 |
| Arena pillar | 1113 to 1116 | `BreakablePropUpdate` | 1 of each |
| Machine-gun turret | 1126 | `machinegun_turret_update_l07` | 6 |

## The Snagglebeast

It has 120 health (data), shown as a meter of six parts of 20. Weapons take three of the parts, and a fall into a pit
takes each of the other three. So the player shoots it, lures it over a bridge, and does that three times.

### Stages

`Moby.command` is the stage, 0 to 8. `command / 3` is the round, `command % 3` is the part of it (code).

| `command % 3` | What happens | It ends when |
|---|---|---|
| `STAGE_OPEN` (0) | It can be hurt. It mostly stands and attacks | a part of the meter is gone: it roars and the shield grows |
| `STAGE_SHIELDED` (1) | The shield is up. It chases the hero | it steps on a bridge and falls |
| `STAGE_FALLEN` (2) | It is in the pit, loses a part of the meter and climbs out | it is out again; the shield went away at the fall |

`STAGE_LAST_FALL` (8) is the third `STAGE_FALLEN`, there is no stage after it: it drops below the pit floor and dies. A
weapon can also kill it, when a hit takes all the health it has left while the shield is down.

What the stages allow (code): an open stage has the sweep, the stomp and the throw, and the suction only in stage 6.
After a pit it first goes to its exit waypoint, without a stomp or a throw. In a shielded stage it chases and throws,
and sweeps only from where it stands. In a fallen stage it has no attack.

### Health and hits

`process_snagglebeast_damage` (code):

- A hit counts only while the shield is gone. Otherwise the shield flashes: its brightness goes to 255 and loses 20 a
  frame.
- The shield (`draw_snagglebeast_shield`) is a sphere of radius 5.8 round joint 9, a little taller than
  wide: 16 strips of 16 pieces. It closes from the bottom up, and is whole at 0.8 of its size. It makes what is behind it
  brighter, and more so after a hit.
- A Blaster shot does 0.2 damage. Classes 121 (a bomb) and 186 (a Doom Bot) do 1. Other hits do their own damage.
- Hits from its own glow ball (class 1049), its own shock wave (1046) or without a sender do nothing.
- When health passes a multiple of 20 going down, it goes to state 11, the shield grows, a looping sound starts and the
  stage goes up by one.
- When health passes 35 or 25, both in stage 6, it wants to make its suction attack.
- In the pit it loses 1 health every 10 ticks, 20 times.

### States

`Moby.state` (code). Each name starts with `SNAGGLEBEAST_`.

| State | Name | What it does |
|---|---|---|
| 0 | `STARTS` | sets itself up, grows to 1.75 times its size |
| 1 | `WAITS` | waits, then chooses an attack |
| 2 | `THROWS` | throws glow balls from both hands, up to 21 in a burst; for a near target |
| 3 | `STOMPS` | four shock waves, at frames 31, 67 and 101 of its animation and at 31 of the next round; shakes the camera |
| 4 | `SWEEPS` | a beam goes over the ground for 60 ticks and lights fires; for a target more than 9 away |
| 5 | `CHASES` | runs after the target, can throw balls while it runs |
| 6 | `LEAVES_PIT` | the same code as chase, right after climbing out |
| 7 | `TURNS` | turns on the spot, then goes back to the state it had |
| 8 | `SUCKS` | pulls the hero in, holds and spins them, and shakes ammo out of them |
| 9 | `BREAKS_PILLAR` | a spinning cone at the pillar the hero stands on, which breaks |
| 10 | `DIES` | explodes, shows the Infobot |
| 11 | `IS_HURT` | roars; then goes to 9 when the hero is on a pillar, else to 1 |
| 12 | `STARTS_FALL` | set by the bridge; turns to the place where the scene of the fall puts the hero |
| 13 | `FALLS` | until it is down |
| 14 | `IN_PIT` | loses health, then chooses where to climb out |
| 15 | `CLIMBS_OUT` | then the next stage and state 6 |
| 16 | `IS_GONE` | raises another moby when there is one, then removes itself |
| 17 | `STATE_17` | nothing |

How the attacks hurt (code). A ball bursts where it lands, with a damage of 1 and a radius of 2. A shock wave does 1 to
the hero when it passes them and they are not above it. The sweep beam itself does nothing, but the fires that it lights
glow for 45 ticks and then do 1 to a hero who is closer than 0.3. The suction beam does no damage. The cone does none to
the hero either, but the pillar explodes, with a damage of 1 and a radius of 3.

The count of balls is not cleared at the start of a burst. When it throws twice with no other attack in between, the
second burst is one ball (code).

The sweep follows a line on the ground: from 8 towards the boss and 4 to the side behind the target, to 2 away from the
boss and 8 to the side that the target faces. The line is moved so that its middle is where the hero will be in 40 ticks
(code).

It starts a chase when the hero is more than 8 away (6 while it already chases, or in a shielded stage). After it has
arrived or its way is blocked it stands for 90 ticks before it tries again.

### Suction attack

The beam is a copy of the Suck Cannon's beam (code: `suck_beam_build`, `suck_beam_update` and
`stop_suck_cannon_suction_effect` have the same steps). It has 10 points with 20 corners each and up to 200 sparks. It
is only for the hero, less than 30 away and within 80 degrees.

When the end of the beam is closer than 0.6 to them, they are caught. They then lose ammo, weapon by weapon, in drops of an
eighth of what they have of that weapon, but at least `ItemDef.min_ammo_drop`.
The first drop of a weapon also has what is left over, and there is one drop a frame, so each weapon is empty after 8.
The ammo lands along path 34, and they can pick it up again.

### Bridges and pits

There are three pits. Over them lie 16 plates (class 1069, `bridge_plate_update`). A plate tips by up to a degree when
the boss stands on it. The middle plate pulls the boss to its centre, makes its whole group fall, and puts the boss in
state 12 with the number of the pit (code).

The boss keeps one bit for each bridge that stands. A pit without a bridge counts as a wall when it looks for its way.
From pit 2 there are two exits. The code looks at the hero to choose one, and takes the farther; but only the height of
that point is used, and the way out is the same.

While it falls, one of two cutscene triggers is started: the one that puts the hero at the nearer place. The plates that
float come up again when the boss is out of the pit (code: `bridge_plate_update`).

### Paths and volumes

All are numbers in the pvars (data).

| Field | Value | Use |
|---|---|---|
| walls | paths 54, 51, 56 | it cannot cross them |
| pits | paths 36, 37, 35 | the same, once the bridge is gone |
| waypoints | path 40 | the points it walks between; `w` 0 to 3 marks the exit points |
| chase | path 45, 200 points | round the arena: it runs to the point nearest to the target, then to the target |
| exits | path 39, 4 points | beside the pits: the height it climbs out to, and chase goals round the middle; pit 2 has two |
| ammo | path 34, 142 points | where shaken ammo lands |
| arena | cuboid 10 | it does nothing while the hero is outside |
| middle | cuboid 43 | between pits 0 and 1; used when both bridges are gone |
| checkpoint | cuboid 17 | set when it dies |

### Pvars, 0x2E0 bytes

| Offset | Type | What |
|---|---|---|
| 0x00 | `MobyBlocks` | pointers to the next three blocks |
| 0x20 | `MobyTargetInfo` | health 0x20, full health 0x24 |
| 0x60 | `ColorFade` | red flash after a hit |
| 0x70 | `MobyWalk` | speed 0x80, turn speed 0x84, angle 0x98, flags 0xA8 |
| 0xC0 | `Vec4` | the place it turns to |
| 0xEF | `u8` | from 2 on, the plates come up while it is still in the pit; 0 in the level (data) |
| 0x100 | `Vec4` | how far it moved in this frame |
| 0x110 | `Vec4` x 5 | start, end, direction, point and mark of the sweep beam or the cone |
| 0x160 | `s32` x 2 | timer and step inside the state |
| 0x168 | `f32` x 2 | turn speed, length of the suction beam or the cone |
| 0x170 | `s32[3]`, `s32[3]` | wall paths, pit paths |
| 0x188 | `s32` x 2, `f32` | waypoint path, ammo path and its length |
| 0x194 | `s16` x 4 | time until the next stomp, suction, barrage, sweep beam |
| 0x19C | `u8` x 2, `s16` | bridges that stand, the pit it is in, ammo in a drop |
| 0x1A0 | `s32` x 3, `f32` | exit path, arena, goal after climbing out, place on the ammo path |
| 0x1B0 | `s32` x 2, `f32` x 2 | meter on the screen and its value, floor of the pit, chase speed |
| 0x1C4 | `u8` x 4, `f32` | hero caught, shield mode, shield brightness, wants suction; shield size |
| 0x1CC | `s32` x 2 | moby shown at its death (the Infobot), moby raised after it (none) |
| 0x1D4 | `u8[4]`, `s32[2][3]` | exit waypoints, cutscene triggers |
| 0x1F0 | `s32`, `u8` x 4 | checkpoint; state and animation after a turn, wait after it arrived or was blocked |
| 0x1F8 | `s32`, `f32` | looping voice, how far the head is thrown back |
| 0x200 | `JointTurn` | the head, joint 11 |
| 0x280 | light block | the light of the beam |
| 0x290 | `s32` x 4 | chase path, suction started, chase frame, middle cuboid |
| 0x2A0 | `Manip` | the big heads cheat, 2.5 times |

### Versions

PAL v1.00 and US test the result of the walk with `== 2`, later versions with `& 2`. PAL v1.00 has its own copy of
`snagglebeast_update`. JP is the same as PAL v2.00.

## Homing mine

It spins in place. It wakes when the hero or a Decoy is (or a Morph-o-Ray chicken) less than 8 away, or a Taunter less than 20 away and 3 up or
down. It then flies at the hero, or at a Decoy or a Morph-o-Ray chicken that is nearer than 8, at up to 6 a second. It
does not fly at the Taunter. In the first 14 ticks it also rises and sinks. It wakes the other mines of its group, when
it has one; none of the placed mines does (data).

It explodes when it is hit, touches a moby, or after 600 ticks; the level only pushes it back. More than 64 from its place it goes away without an
explosion.

Pvars: `MobyTargetInfo` 0x20 (Taunter 0x38), place 0x60, speed 0x70, group to wake 0x74, time left 0x78, rise or sink
timer 0x7C.

## Diving mine

It flies on a path. Another moby, the mine group (class 871, `mine_group_update` in `taxi_platform.c`), holds the path
and gives it a new goal. It dives when it sees the target within the range and angle of its group, or when a Taunter is
near. It explodes like the homing mine, but not after a time: it has a time of 600 ticks for its dive, which nothing
counts down (code). When the group is destroyed, all its mines explode. More than 64 from its place a mine goes away
without an explosion. The group puts a dead mine back after its linger time.

| Mine, pvars | | Group, pvars | |
|---|---|---|---|
| 0x20 | `MobyTargetInfo` | 0x70 | path |
| 0x60 | velocity | 0x74 | group of its mines |
| 0x70 | place where it started | 0x78 | how many mines |
| 0x80 | goal, from the group | 0x7C | speed, 7 a second |
| 0x98 | time until it comes back | 0x80 | space between mines |
| 0x9C | dive speed | 0x84 | linger time, -1 (never) in all four |
| 0xA0 | its group | 0x88 | view angle, 30 degrees |
| 0xA4, 0xA8 | turn speeds | 0x8C | view range, 8 |
| 0xAC | rise or sink timer | | |

The game's own text for class 871 is "Moby 871 could not find mines for group %d". Some lists from outside call it a bolt
crate, which is wrong.

## Arena pillar

Four pillars stand around the arena. The hero can stand on all four, 4 above the arena, out
of reach of most attacks (tested: in 20 seconds of shock waves and a sweep the hero was not hit there, and lost all 4 health
on the ground in 10). In another try one hit came after 13 seconds. Only the cone
of state 9 breaks one: its hit has the damage 1.000123, a number that nothing else uses as far as was seen. The pillar
then leaves 12 rocks and an explosion. The code also takes the hit from class 1045 in state 8, but level 7 has no such
moby.

Pvars: number of rocks 0x00 (12), size 0x04 (4, 9, 4).

## Machine-gun turret

It turns to and fro between the directions of two marker mobys, at 10 degrees a second, and fires every 6 ticks. Far
from the hero it fires at half or a third of that rate. A test for a quarter, more than 120 away, can never be true,
because the test for 80 comes first.

A hit makes it spin for 60 ticks, sink 0.7 into the ground for 180 ticks and come up again. It cannot be destroyed.

Pvars: markers 0x70 and 0x74, speed 0x78, timer 0x7C, direction 0x7E, first and last angle 0x80 and 0x84, angle now
0x88, range 0x8C, height 0x90, steps of a burst 0x94 (8) and of the pause after it 0x98 (0), steps left 0x9C, kind of
shot 0x9E. In a burst it fires on every second step. Without a pause it has no bursts and fires on every step, and that
is so for all that are placed.

## Unknown

- The rest of the boss's pvars 0xD0 to 0xFF: numbers are there, no reader was found. 0x26 (written by several mobys when a hit makes them flash), `ammo_path_length`,
  `suction_cooldown`, `chase_speed` and `start_waypoint` are only written.
- Names for the two fields of `Hero` that are written while they are caught: the place and direction they are held in.
- `snagglebeast_start_cleared_word`: set to 0 at the start, no reader found.
- What mobys 867, 869 and 1045 were: no level of any version has them.

No text of the game names 1046, 1049, 1069 and 1113 to 1116. Their models are a flat sheet of 4 by 4 (the shock wave), a
glowing blue ball, a plate of the bridge, and four pillars of rock (data).
