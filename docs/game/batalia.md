# Batalia's objects

The objects of three files in `src/overlays/l08_batalia/` (level 8), and what the hero does with them:

- [`bomb_and_scoutbot.c`](../../src/overlays/l08_batalia/bomb_and_scoutbot.c): the bomber tanks, the bomb throwers,
  the water, the shuttle, the guided rockets and the small fighters.
- [`cannon_gunship_bolt_thief.c`](../../src/overlays/l08_batalia/cannon_gunship_bolt_thief.c): the big cannon, the
  large and the small gunships, the bolt thieves and an older kind of bolt.
- [`commando_deserter_and_effects.c`](../../src/overlays/l08_batalia/commando_deserter_and_effects.c): the heavy
  gunship, the gates and doors, the mines, the fires, the commando, the deserter, the plumber, the hints and some
  moving surfaces.

The vars that more than one of them reads are in [`include/pvars/batalia.h`](../../include/pvars/batalia.h). Two small
files, `offset_effects.c` and `axis_roll_matrix.c`, have three particles and a matrix. The scoutbots and the
paratroopers are in `src/overlays/shared/scoutbot_and_paratrooper.c`: see [shared_enemies.md](shared_enemies.md).

Tags: (measured) was read from the level's own data in the PAL 2.00 files: placed objects, their vars, the mission
list. (assumed) has no proof. What has no tag is what the matched C does. (tested) was seen in the
[running game](testing_in_game.md).

Common to all: state 0 sets the object up once. Times are in [ticks](README.md#words). #N is the
number of an object in the level.

## Missions and order of events

The mission list (measured) has seven entries:

| Mission | Shown from | Done when |
|---|---|---|
| Scout the area | the start | the hero has been on the grind rail (special item 47) |
| Ride the grind rail | special item 47 | map point 56 changed: the hero talked to the deserter |
| Buy Deserter's Infobot | map point 56 | Gaspar (level 9) is unlocked |
| Talk to the Commando | the start | map point 55 changed: the hero had the first talk with the Commando |
| Meet the Commando at city | map point 55 | Orxon (level 10) is unlocked |
| Explore the walled city | Orxon is unlocked | map point 57 changed: the hero talked to the plumber in the city |
| Destroy the bombers | map point 57 | the hero has the Metal Detector |

1. **The deserter** (#819) is at the end of the grind rail. For the rail the hero needs the Grindboots. Their infobot
   costs 2000 bolts and unlocks Gaspar.
2. **The commando** (#814) is near the ship. After the first talk they are at a second place, before the city; the
   shuttle takes the hero there. The second talk unlocks Orxon, sets a checkpoint and saves the game.
3. **The walled city** is behind a magnetic shaft, for which the hero needs the Magneboots. Its gates open with bolt
   cranks.
4. **The plumber** (#820) has the hero shoot down the four gunships with the big cannon (#339). The prize is the Metal
   Detector.

Entries of `gSpecialItems` that belong to the level:

| Entry | Set when |
|---|---|
| 44 | the commando had the first talk. It is also the entry of the first guided rocket: the shuttle that is scenery and its rocket are gone on the next visit. If that rocket hits first, the commando skips the first talk on the next visit |
| 45 | the second guided rocket broke its wall |
| 46 | the tanks broke through their wall |
| 47 | the hero was on the grind rail |
| 48 to 52 | one of the five gates is all the way open |
| 53 | the Trespasser door is open |

## Table

| Class | Object | Update | Placed |
|---|---|---|---|
| 152 | bolt that hangs in the air | `bolt_pickup_update` | 0 |
| 248 | bomb of a bomb thrower | `batalia_thrown_bomb_update` | 0 |
| 253 | bomber tank | `bomber_tank_update` | 4 |
| 327 | water | `water_surface_update` | 1 |
| 333 | bomb thrower | `blarg_bombthrower_update` | 8 |
| 424 | shuttle | `batalia_shuttle_update` | 2 |
| 425 | bomb of a tank | `bomber_tank_bomb_update` | 0 |
| 435 | guided rocket | `GuidedRocketUpdate` | 2 |
| 438 | small fighter | `small_fighter_update` | 25 |
| 440 | big cannon | `batalia_cannon_update` | 1 |
| 441 to 443, 445, 448 to 451, 464, 465 | parts of the gunships | `gunship_part_update` | 0 |
| 444 | large gunship | `gunship_update_l08` | 1 |
| 452 | bolt thief | `Batalia_BoltThiefUpdate` | 3 |
| 462 | small gunship | `small_gunship_update` | 2 |
| 463 | heavy gunship | `heavy_gunship_update` | 1 |
| 467, 472 | doors that rise | `lift_door_update` | 1, 3 |
| 468, 469 | the two halves of a big gate | `crank_gate_update` | 5, 5 |
| 600, 1649 | moving surfaces | `moving_surface_update`, `second_moving_surface_update` | 1, 1 |
| 621 | mine | `landmine_update` | 25 |
| 671 | fire | `fire_update` | 3 |
| 1130 | commando | `commando_update` | 1 |
| 1144 | deserter | `batalia_deserter_update` | 1 |
| 1283 | plumber | `the_plumber_batalia_update` | 1 |
| 1349 | Helpdesk hints | `help_hints_update_l08` | 1 |
| 1553 | sparks of the infobot in scenes | `infobot_sparks_update_l08` | 1 |
| 1641 | steam vent | `steam_vent_update` | 2 |
| 1844 | object that breaks (1845 stays, 1846 and 1847 fly) | `BreakableL08_Update` | 18 |

## Those who talk

All three use `DialogState` (`include/structs/dialog.h`): `step` is what is said next, `last_step` what was said last.

**Commando (1130)**, states COMMANDO_STARTS, FIRST_TALK, TALKS, IN_SCENE. After the first talk they stand at place 19
of the level (measured) and entry 44 is set. `last_step` 3 means that they told all: Orxon is unlocked, the mission is
done, the game is saved and they are gone.

**Deserter (1144)**, states DESERTER_STARTS, WAITS, TALKS. When the hero comes within 8 the mission is done. They talk
to a hero who has stood on firm ground for half a second. After `last_step` 4 Gaspar is unlocked and they are gone.

**Plumber (1283)**, states PLUMBER_STARTS, TALKS, HERO_IN_CANNON, GIVES_REWARD. At `step` 2 the checkpoint is set
beside them and the hero is put into the cannon. The cannon reports with `tell_plumber_result`: 1 (won) makes
them say step 3, after which come a movie, the Metal Detector and a save; 0 (lost) makes them say step 4, after which
the hero comes back at the checkpoint.

They look at the hero while that one moves within 8 and in front of them, and for two seconds after they stop. When
the hero leaves, that ends at once. Else they pick another place to look at every 3 to 5 seconds. The turn is shared
between body and head, and the head takes half of it or more. With the big head cheat the head is 2.75 times as big, in
scenes too, but there that of the plumber is 2.3 times. In some shots the camera moves a little so that it fits.

## The cannon and the gunships

**Big cannon (440)**, states CANNON_IS_EMPTY and CANNON_IS_USED. The hero gets in through the plumber, or by standing
in it once the mission is done, and can then leave with Triangle. The stick aims, Circle fires the two barrels in
turn. A shot follows the rocket that is less than 4 degrees off the sights.

- It has 200 health; a rocket takes 60. The display shows a radar on the right and the health on the left. BUG: the
  ships in the radar are not mirrored when the level is.
- When no rocket is on its way out, the ship nearest to the middle of the picture is told to fire one. The pause
  between two is 285, 240, 195 and 150 frames with 4, 3, 2 and 1 ships left, the speed 10, 12.5, 15 and 17.5.
- Without health the hero is thrown out and the plumber says that it was lost. Without ships they have won and the
  hatch opens.

**Gunships.** A large one (444, #340), two small ones (462, #347 and #348) and a heavy one (463, #349). All have the
same states: SHIP_PATROLS along one path round the city, with a rocket every 5 to 10 seconds, which turns to a random
way; SHIP_GOES_TO_ATTACK once the hero is in the cannon; SHIP_ATTACKS along a second path round the cannon;
SHIP_EXPLODES.

A ship is built from parts that hang on it (`ShipPart`) and can only be hurt in SHIP_ATTACKS. Among the parts are
wheels with 8 pods each: three wheels for the large ship, one for the others. A hit gives points, more for a pod than
for the body. Each 8 points (12 for the heavy one) take a pod off, and without pods the ship explodes. Parts that come
off fall with a trail of smoke and make a splash in the water (`gunship_part_update`).

**Guided rockets (435).** Those from a ship go to a place 70 from the cannon first (ROCKET_GOES_OUT), then fly into it
(ROCKET_ATTACKS). Two more stand in the level (ROCKET_WAITS, then ROCKET_ON_PATH): #312 belongs to the shuttle that is
scenery, #313 breaks a wall. Nearly any hit destroys a rocket that is not on its path.

**Small fighters (438).** 25 of them fly round paths 97 to 102 (measured). One hit makes them fall. Shot down from the
cannon they give skill point 12.

## Enemies on the ground

**Bomber tank (253)**, 9 health.

| State | What it does |
|---|---|
| TANK_DRIVES | goes round its path; a target within 20 makes it fire |
| TANK_FIRES | fires bombs from two barrels until the target is 22 away |
| TANK_WAITS_FOR_CRANK | #293 only: not there until bolt crank #296 is turned all the way |
| TANK_BEHIND_WALL | #294 and #295: not there until a target comes into their area; then they break through the wall |
| TANK_WRECKED | drives on and smokes; it has 6 more health and is then gone |

Its bombs explode on what they hit, for 1 damage within 1. Destroying the tanks with Sand Mice gives skill point 13.
BUG (assumed): the skill point asks for all four tanks, but two of them are enough.

**Bomb thrower (333)**, 2 health. It runs to a bush of its group (THROWER_RUNS), hides (THROWER_HIDES) until
the hero is 8 to 20 away and in the picture, comes out, throws a bomb (THROWER_THROWS) and goes back in. After a hit,
after 4 seconds on the way, and when the hero is less than 6 away, it takes another bush. In a bush nothing
hits it. The bomb bounces and explodes after two seconds of rest, or when it touches somebody.

**Bolt thief (452).** Three (#341 to #343) wait near a row of bolts and run along a path to take them before the hero
(THIEF_COLLECTS), then flee along path 52. BUG: they look for class 633, the older bolts, and the level has only class
13. So they run and take nothing. One hit throws a thief into the air; it explodes where it lands.

**Mine (621).** All 25 only wait. One explodes when it is hit, when the hero touches it, or when they fall against it
on the grind rail. Code for a mine that moves along a path is there, but nothing found starts it.

## Doors, gates and the shuttle

**Big gate (468 and 469).** Five gates of two objects that move the same. Each turns round a point 30 below it, as far
as its bolt crank (#296 to #300) is turned. Only class 468 has the sound. All the way open, that half stays so for
this visit and sets its entry of `gSpecialItems`; the other half still follows the crank.

**Doors that rise (467 and 472).** Their height follows a driver. #350 has the Trespasser pad #754 and goes up when
that is solved. #362 and #363 follow bolt crank #300. #361 has none: it is part of the wall that the tanks break, and
removes the pieces of it on a later visit. The US version and the first PAL version lack that last part.

**Shuttle (424).** #310 takes the hero from the ship to the city or to the cannon, and back: SHUTTLE_WAITS,
SHUTTLE_FLIES. Where it goes depends on the missions that are done. Triangle starts it, and a path keeps the hero on
board. It starts slowly, ends slowly and turns round in the last fifth. #311 is scenery.

## Fires, surfaces and the rest

**Fire (671).** A flat sheet with its upper edge in an arc. `draw_fire` moves each point of it with
two waves and a noise, slides the texture over it, and makes sparks and smoke along the upper edge. The vars
(`FireVars`) also allow a light that wanders, but the three fires of the level have none (measured). Its error texts
call the class M671. BUG: the sparks of the left half get a negative alpha.

**Moving surfaces (600 and 1649).** Three models over each other are drawn in six passes. Each pass has a texture that
slides, and is mixed with, added to or taken from the picture. Two passes fade between 20 and 84 from the camera, and
farther away a part of the textures stands still. 600 is a waterfall and 1649 a stream (tested: each is gone
when the object is hidden). The code is the same as in
Pokitaru (`layered_render_batches.c`).

**Hints (1349).** They tell the hero to get or use the Grindboots at the start of the rail and the Magneboots at the
shaft. A hint comes again when the hero was away for 8 to 18 seconds (7 to 22 at 50 Hz). The same object gives skill point 11, for riding from
cuboid 27 to cuboid 28 without a collision.

**Older bolts.** `old_bolt_update` and the three functions after it belong to the bolts of class 633, which
is not in the level.
