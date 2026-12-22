# The fight with Qwark's starfighter

The boss of Gemlik Base (level 13). The hero flies a jet and shoots at Qwark's starfighter between asteroids. The rest
of the level is in [gemlik.md](gemlik.md), which also says where facts come from: **(code)** is all without a tag,
**(data)**, **(assumed)**.

| What | Where |
|---|---|
| the starfighter's update, its attacks, its tractor beam | `src/overlays/l13_gemlik/qwark_starfighter_and_forcefield.c` |
| how it moves, is hurt, talks and fires; escorts, asteroids, rockets, mines | `src/overlays/l13_gemlik/space_fighters_and_rockets.c` |
| the hero's jet, its radar, guns and rockets | `src/overlays/l13_gemlik/turrets_and_fighter_jet.c` |
| stops the base during the fight | `src/overlays/l13_gemlik/moby_group_switches.c` |
| states, stages, lines and pvars | `include/pvars/gemlik.h` |

The jet of `src/overlays/l17_fleet/fighter_jet_and_turrets.c` is a copy of this one with changes.

## The hero's jet (class 69, moby 116)

Triangle within 2 m of it, or the first meeting with Qwark, puts the hero in. The picture fades to dark, 65 classes of
the base stop (`switch_base_classes`), and the flight starts 3 m above the ground. In the air the jet is a quarter of its
size.

| Pad | |
|---|---|
| left stick | turns: 42 degrees per second, 54 with L3 held. Up and down 80 degrees at most |
| Cross | 30 m/s instead of 24 |
| Square, L1 | guns: a shot every 4 ticks, 400 m/s |
| Circle, R1 | a rocket, one each 30 ticks. 10 at the start, 20 at most |
| Right | another target |

- **Arena**: cuboid 10. From 50 m away from the middle of the level on, the jet is turned back to the middle of the
  arena: very little at first, wholly at the edge.
- **Target**: `target` is the one in the marks, `locked_target` the one that rockets go to. A timer starts at 575 when a
  target is taken; below 500, so after 75 ticks, it is locked.
- **Health**: 255. A crash into a moby costs 5. A crash into the level destroys the jet.
- **Shot down**: the jet explodes. After 240 ticks, and not before Qwark has said his line, the hero is back at the last
  checkpoint and the jet where it stood. What puts the starfighter back then was not found in these files.
- **Leaving**: the pause menu has a way out of the flight (`FREEZE_LEAVE_FLIGHT` in `src/game/gameplay/freeze.c`). The
  hero is put to cuboid 36 (data), and the starfighter goes through `STARFIGHTER_RESETS`: a new try starts from the
  beginning.

| State | Name | |
|---|---|---|
| 1 | `JET_STANDS` | the hero can get in |
| 2 | `JET_FADES_TO_FLIGHT` | |
| 4 | `JET_FLIES` | `fly_fighter_jet_l13` does the flying |
| 5 | `JET_LANDS` | the flight is broken off |
| 6, 7 | `JET_IS_SHOT_DOWN`, `JET_WAITS_FOR_RESPAWN` | |
| 8, 9 | `JET_ENDS_MISSION`, `JET_IS_DONE` | the starfighter is beaten |

While `Moby.command` is `JET_IS_HELD`, the tractor beam moves the jet.

## The starfighter (class 388, moby 423)

It has 180 health (data), in six parts of 30. Ten parts of it and a weak spot are mobys of their own, which
`update_moby_joint_attachments` moves along each frame. `Moby.command` is the stage, `Moby.state` what it does.

| Stage | Name | It fires | Weak spot, joint |
|---|---|---|---|
| 0 | `STAGE_ARRIVAL` | nothing; it comes along its first path | none |
| 1 | `STAGE_ROCKETS` | 11 homing rockets, one every 60 ticks, then 300 ticks nothing | 13 |
| 2 | `STAGE_ROCKETS_AND_MINES` | in turn 4 to 6 rockets, one every 60 ticks, and 20 to 50 mines, one every 20 ticks | 12 |
| 3 | `STAGE_BEAM_AND_ROCKETS` | the tractor beam, and rockets | 11 |
| 4 | `STAGE_SHIELD` | nothing, and nothing hurts it. Its eight escorts fight | none |
| 5 | `STAGE_BEAM_AND_BOTH` | the beam, rockets and mines | 10 |
| 6 | `STAGE_BEAM_AND_BOTH_2` | the same; the side that a rocket comes from is random | 9 |
| 7 | `STAGE_LAST_MINES` | mines, one every 20 ticks | 20 |
| 8 | `STAGE_BEATEN` | it falls | |

In stages 3, 5 and 6 a timer of 120 ticks runs after each rocket and one of 240 ticks after each mine (`rocket_timer`).
Until it is over there is no tractor beam and no change between rockets and mines.

Each stage but the fourth ends when a sixth of the health is gone. Then a part breaks off (four of them before the
last stage), the jet loses its target, and Qwark says a line. The fourth ends when all eight escorts are shot down.

The lines that Qwark said in a stage are bits in `lines_said` (`StarfighterLinesSaid`), so each comes once. The shield of
the fourth stage is a moby of its own: it starts, grows, stands, fades and ends (`StarfighterShieldState`).

**Damage.** A shot of the guns does 0.3 on the weak spot and 0.1 on anything else. A rocket of the jet does its full
damage on the weak spot and half of it elsewhere. In stage 7 all damage is half as much again. Its own rockets and
mines, and asteroids, do nothing to it.

**Moves.** It flies along one of its paths (20 to 23, data), away from the hero: the nearer the hero, the faster. Which
path belongs to which stage is in `qwarks_starfighter_command_path_slots`.

**Tractor beam.** It starts when the hero is 60 to 100 m away.

1. The beam grows towards the jet at 40 m/s. It breaks off when it hits the ground or an asteroid, when the starfighter
   is out of the picture, or when the jet is more than 100 m away.
2. When it has the jet, it pulls that to 30 m away from the starfighter at 15 m/s, and lets the jet turn away by only 22
   to 32 degrees. A homing rocket comes every 60 ticks.
3. It ends 600 ticks after its start. After the last rocket it waits for 120 ticks before it lets go.

**A long fight gets easier.** The time counts from the first start of the fight. A new try that starts more than 156
seconds later has 120 health instead of 180, and one after 246 seconds 102. The timer for the lock of a target then
starts at 564 and 545 instead of 575, so the lock is there earlier.

| State | Name | |
|---|---|---|
| 1 | `STARFIGHTER_WAITS` | hidden, until the hero flies |
| 2 | `STARFIGHTER_ARRIVES` | |
| 3, 4 | `STARFIGHTER_FLIES`, `STARFIGHTER_FLIES_AND_FIRES` | the same moves; in the first stage 4 is while it fires 11 rockets, 3 the 300 ticks after them |
| 5 | `STARFIGHTER_PULLS` | the tractor beam |
| 6 | `STARFIGHTER_HAS_WON` | the jet is destroyed; one of four lines, in turn |
| 7, 8 | `STARFIGHTER_FALLS`, `STARFIGHTER_EXPLODES` | along path 45 (data), with a camera of its own |
| 9 | `STARFIGHTER_RESETS` | the player left the flight: all is as at the start |

When it is gone, `gemlik_scene_controller_update` plays the last scenes.

## What it fires

| | Homing rocket (82) | Mine (83) |
|---|---|---|
| Goes | to where the jet will be. Flies straight on when it has lost it | drifts; within 60 m of the jet it is drawn to it |
| Damage | 10 within 5 m | 16 within 4 m |
| Can be shot | yes | yes, 20 health |

In its last 120 ticks a rocket's flight follows its nose less and less, so at the end it flies straight on.

BUG: a rocket's first velocity is read from a wrong place, 0xC0 in the pvars of its owner. In those of the starfighter
that is a path number and pointers, which are almost 0 as floats, so it does not show.

## The escorts (class 111)

Eight Blarg fighters with 9 health (data) wait, hidden, until `STAGE_SHIELD`. Each comes along its own path (24 to 31,
data) and keeps to a point of it that is 30 m or more from the middle between the starfighter and the jet. Within 110 m
and in the picture it fires for up to 10 seconds, at where the jet will be, first beside it and then nearer and nearer.
At most three fire at a time. One that is shot down drops health (6 of 10 times), ammo (1 of 10) or nothing, and takes
one from `StarfighterVars.fighters_left`.

## Asteroids (class 212)

130 in group 46 (data). One sets out when the hero flies and it is in the picture or within 40 m. It bounces off what it
touches, and breaks when it is hit or when what it touches is not a whole asteroid. Each piece has a quarter to three
quarters of what is left of the size, down to a fifth of the normal one. Within 20 m of the hero the explosion hurts.
One that was out of the picture for 6 seconds goes back to its place, and a piece away after 2.
