# The objects of Drek's fleet

The objects of three files in `src/overlays/l17_fleet/` (level 17), and what the hero does with them:

- [`robot_dog_and_shuttle.c`](../../src/overlays/l17_fleet/robot_dog_and_shuttle.c): the senses and the head of the
  robot dogs, the shuttle, the watcher with the hints and skill points, two far beams, the Blarg ships and two props
  that break.
- [`fighter_jet_and_turrets.c`](../../src/overlays/l17_fleet/fighter_jet_and_turrets.c): the beams, the turrets and
  their shots, the spinning blades, the floating mines, the doors, the fighter jet, the lifts for the Magneboots, and
  the update of the robot dogs.
- [`moby_class_flag_update.c`](../../src/overlays/l17_fleet/moby_class_flag_update.c) and
  [`trail_particles.c`](../../src/overlays/l17_fleet/trail_particles.c): a switch for all objects of a class, and two
  particles.

The vars that more than one of them reads are in [`include/pvars/fleet.h`](../../include/pvars/fleet.h). The
sentrybots, the seeking mines, the spiderbots and the force fields are in `src/overlays/shared/sentrybot.c`:
see [shared_enemies.md](shared_enemies.md).

Tags: (measured) was read from the level's own data in the PAL 2.00 files: placed objects, their vars, the mission
list. (assumed) has no proof. What has no tag is what the matched C does. (tested) was seen in the [running game](testing_in_game.md).

Common to all: state 0 sets the object up once. Times are in [ticks](README.md#words). #N is the
number of an object in the level.

## Missions and order of events

The mission list (measured) has two entries, both shown from the start:

| Mission | Done when |
|---|---|
| Find the coordinates for Drek's laser | Veldin (level 18) is unlocked |
| Swim through the water tanker | special item 120 is set: the hero found the Codebot |

1. The hero starts at the launch bay. The shuttle #605 waits at the observation deck, and flies from there to the
   launch bay and back.
2. On the way inside the ships they pass beams, spinning blades, doors and robot dogs. The first force field opens for
   a hero in the Hologuise, and the watcher tells them about it.
3. On the outside of a ship they walk with the Magneboots. Lifts carry them from one side to the other. Eight turrets
   fire at them there.
4. The fighter jet #550 stands on a deck. In it the hero destroys the eight turrets.
5. The water tanker is another way: a long swim, which needs the Hydro-pack.

The order of 2 to 5 is from the places of the objects (assumed).

## Table

| Class | Object | Update | Placed |
|---|---|---|---|
| 99 | beam | `fleet_beam_update` | 35 |
| 347 | turret | `dreks_fleet_turret_update` | 8 |
| 669 | spinning blades | `spinning_blades_update` | 15 |
| 835 | floating mine | `floating_mine_update` | 6 |
| 1359 to 1364, 1367, 1369, 1372, 1373 | half a door | `fleet_door_update` | 52 |
| 1368 | shot of a turret | `fleet_turret_shot_update` | 0 |
| 1379 | fighter jet | `fleet_fighter_jet_update` | 1 |
| 1380 | lift for the Magneboots | `magnet_elevator_update` | 4 |
| 1382 | robot dog | `robot_dog_1382_update` | 40 |
| 1448 | shuttle | `shuttle_1448_update` | 1 |
| 1470 | watcher: hints, skill points, camera | `fleet_watcher_update` | 1 |
| 1562 | sparks of the infobot in scenes | `infobot_sparks_update_l17` | 1 |
| 1772 | far beam | `far_beam_update` | 2 |
| 1843 | Blarg ship | `blarg_ship_1843_update` | 60 |
| 1873, 1876 | props that break | `shattering_prop_update_l17`, `breakaway_prop_update` | 28, 24 |

## The fighter jet

`fleet_fighter_jet_update` has the states, `fly_fighter_jet_l17` flies.

| State | What happens |
|---|---|
| JET_WAITS | the hero within 2 gets in with Triangle |
| JET_FADES_OUT | the picture goes dark, and the jet starts in front of the turrets |
| JET_FLIES | the player flies |
| JET_IS_LEFT | the hero gets out before the end; nothing found starts it here |
| JET_DESTROYED | the hero comes back at the last checkpoint, and the jet waits as before |
| JET_MISSION_DONE | both stand on the deck again, 3 seconds after the last turret |
| JET_GONE | the mission is done: the jet is deleted once the picture is back |

- **Buttons.** The stick steers, L3 makes the turns sharper, Cross goes faster (speed 0.5 in place of 0.4 a frame). L1
  or Square fires the guns every 4 frames, from both sides in turn. R1 or Circle fires a rocket every 30 frames, from
  four tubes in turn. Right drops the target of the rockets.
- **Health.** The jet starts with 255 of 256. A crash into an object costs 5; one into the level or a turret destroys
  it. It has 10 rockets at first and 20 at most.
- **Lock.** `update_fighter_jet_target_lock` picks a target near the sight. The lock is ready after 100 frames and
  ends after 600. It is lost at once when the target is not drawn, or leaves the sight before the lock is ready; after
  that when it is out of the sight for a second.
- **Edge.** The jet stays in cuboid 143 of the level: `adjust_fighter_jet_steering_for_flight_bounds` turns the
  steering back where it would leave it within a second.
- **Display.** `DrawFleetHud` draws the radar, the lock, the rockets that are left, the sight, warnings and the
  health. BUG: the turrets are always in the middle of the radar.
- **Versions.** In the later versions (PAL 2.00 and Japan) the hero cannot get in while in some other states, for
  example while they fly a Visibomb, and they enter the state for riding when they get in. In the US version and the
  first PAL version they enter it after the fade.

The flight, the radar and the display are nearly the same as in Pokitaru and Gemlik.

**Turret (347)**, 15 health; only the weapons of the jet hurt it. TURRET_WAITS; TURRET_FIRES_AT_PLACE while the hero
walks on the hull, and its shots kill them at once by electricity (tested); TURRET_FIRES_AT_JET, when it also sends ships; TURRET_EXPLODES. The mission of the turrets and the
jet is number 7 of the level (measured); it is not in the mission list. When that is done it is gone from the start.
Seven Blarg ships belong to each turret, spread over a path by `spread_blarg_ships_on_path`.

**Blarg ship (1843).** Most fly round on a path. Shot down, they come back when nobody looks. The four of the last
group are hunters: hidden until a turret sends one (`try_activate_blarg_ship_from_list`), then in front of the jet,
where it fires at the hero until it is hit or out of the picture. BUG: the angle to its side is worked out and not
used. BUG: the test whether it can be seen reads `pos.w`, which is not its size.

## The shuttle

States SHUTTLE_STARTS, SHUTTLE_WAITS, SHUTTLE_FLIES, SHUTTLE_LANDS. It has two stops: LAUNCH_BAY and OBSERVATION_DECK
(`ShuttleVars.stop`). The hero gets on, Triangle answers the question, and a flight of 900 ticks begins. The hero is
held at a place far above while the shuttle and the camera follow their paths, and stands at the other stop when it is
over. After the first flight it is always at the stop that is nearer to the hero.

## Inside the ships

**Beam (99).** It hits what is in the way, at most 13 far, and pushes the hero away for 1 damage. Some move to a place
or to another beam and back (BEAM_MOVES), 12 of them to a place and 15 to another beam (measured). The code also knows
beams that are there only while the hero is in a box, but the level has none (measured).

**Spinning blades (669).** Three blades that turn by 38 to 118 degrees a second, some of them the other way round
(measured). They turn and hit only while `is_hero_in_water_or_dying` says so (the hero is in the water), and hit only
when they are within 30.

**Doors.** Each half slides 2 aside, at 3 a second: DOOR_IS_CLOSED, DOOR_OPENS, DOOR_IS_OPEN, DOOR_CLOSES. It opens
for the hero in one box or for an opener, and closes when neither the hero, the camera nor the opener is
near any more. Upside-down doors open only for a hero with the Magneboots on.

**Lift for the Magneboots (1380).** It carries the hero from one side to the other and turns over on the way; one of
the four (#553) stays upright and works only with the Magneboots on. It leaves when the hero stands on its middle, and
comes when they are near its other end (within 32). LIFT_WAITS_AT_TOP and LIFT_WAITS_AT_BOTTOM, LIFT_CARRIES_UP and
LIFT_CARRIES_DOWN with the hero, LIFT_RISES and LIFT_SINKS empty. `Moby.command` stays
LIFT_WITHOUT_HERO: nothing found sets LIFT_WITH_HERO. While the hero hangs on it, a path is moved along
that keeps them on.

**Floating mine (835).** It explodes when anything but another mine hits or touches it.

**Props (1873, 1876).** Any hit from another object breaks them.

**Robot dog (1382)**, 1 health.

| State | What it does |
|---|---|
| DOG_IDLE | stands; a hero near it is noticed |
| DOG_NOTICES, DOG_WATCHES | looks up, and turns with the hero |
| DOG_GREETS | the hero wore the Hologuise when the dog had looked at them |
| DOG_THREATENS | the hero did not |
| DOG_GETS_READY, DOG_RUNS, DOG_BITES | the hero came into its place, in the Hologuise too, or a Taunter called it |
| DOG_GOES_HOME, DOG_CALMS_DOWN | after that |
| DOG_IN_CANNON | the Suck Cannon has it |
| DOG_THROWN | a hit killed it: it flies away and explodes |

It is there only while the camera is in its rooms. Its three lights pulse, faster the angrier it is: green when it is
calm, red when it is alert or angry. BUG: `calm_timer` is set and never counts down, so a dog that watches does not go
back to idle through it. BUG: the test for `hide_room` asks for cuboid -1; no dog of the level has such a room
(measured).

## The watcher (1470)

Nobody sees this object. It

- tells the hero about the Hologuise at the first force field, and about the Hydro-pack at the water;
- turns the camera when the hero first comes to the turrets: WATCHER_SHOWS_FAR, then WATCHER_SHOWS_NEAR;
- gives skill point 27 when no sentrybot and no robot dog is left outside one box of the level, and skill point 28 for
  the swim from box 139 to box 140 or 141 without losing health.

## Far away

**Far beam (1772).** `draw_far_beam` draws a beam that ends at y -8000, with five lights at its end. The
same object sets how deep the hero may fall: at the turrets they fall out of the level at height 150, elsewhere at 10.

Left over: the waving surfaces (`draw_moby_radial_ripple_mesh_pair` and the two after it) and the reflections
(`draw_reflection_strips` and the three round it) have no object in the level.
