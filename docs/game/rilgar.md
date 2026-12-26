# Rilgar's objects

The objects of three files and two small ones:

- `src/overlays/l05_rilgar/electric_gate.c`: gates and doors, the sewer, the lifts and taxis, the race girl, two sellers,
  the sea and the Helpdesk hints.
- `src/overlays/l05_rilgar/sharkigator_and_faucet.c`: the sharkigators, the traffic in the sky, the Extermibots and
  their tanks, the racers and their amoeboids, the water and what floats on it.
- `src/overlays/shared/trigger_switches_and_hoverboard.c`: triggers, faucets, buttons, lamps, the hoverboard, its rings
  and its camera. Most of them are in other levels too.
- `src/overlays/l05_rilgar/triggered_rotor.c`: the double doors. `src/overlays/l05_rilgar/velocity_particles.c`: how the
  particles of the drain covers and the spray pipes are made.

Tags: (seen in game code) is what the matched C does. (measured) was read from the level's own data in the PAL 2.00
files: class table, placed objects, their vars, and the models. (assumed) has no proof. (tested) was seen in the
[running game](testing_in_game.md).

Common to all: state 0 sets the object up once. `trigger` is the number of another object of the level, and the object
starts when that one's `command` is not 0; for all that have one it is a floor button, class 830 (measured). Its
`command` is 1 when pressed, and 2 from the start when it was pressed before or its mission is done. A mission is done
when its byte in `saved_mission_state` is 255. Times are in [ticks](README.md#words).

| Class | Object | Update | Placed |
|---|---|---|---|
| 35 | sharkigator | `rilgar_sharkigator_update` | 5 |
| 79 | scenery ship | `scenery_ship_update` | 30 |
| 133 | small amoeboid | `amoeboid_update` | 20 |
| 258 | spatial trigger | `moby_spatial_trigger_update` | 3 |
| 341 | Insta-Faucet | `hydrodisplacer_faucet_update` | 3 |
| 439 | hoverboard | `hoverboard_update` | 1 |
| 623 | Extermibot | `extermibot_update` | 56 |
| 625 | Extermitank | `extermitank_update` | 4 |
| 717 | hoverboard racer (Skid McMarx) | `SkidMcMarxUpdate` | 4 |
| 810 | floating platform | `floating_platform_update` | 4 |
| 812 | box | `box_update` | 25 |
| 823 | searchlight | `searchlight_update` | 4 |
| 830 | floor button | `floor_button_update` | 25 |
| 831 | water tile | `WaterSurfaceUpdate` | 52 |
| 838 | electric gate | `electric_gate_update` | 26 |
| 841 | fog zone | `fog_zone_update` | 1 |
| 843 | sliding door leaf | `sliding_door_update` | 16 |
| 844 | drain cover | `drain_cover_update` | 3 |
| 846 | pipe grating | `pipe_mounted_grating_update` | 3 |
| 852, 853 | rising bridge: leaf, post | `rising_bridge_update` | 14, 7 |
| 855 | spray pipe | `spray_pipe_update` | 7 |
| 877 | lift | `elevator_with_button_update` | 6 |
| 879 | sea | `ocean_rilgar_update` | 1 |
| 893 | latched door leaf | `latched_door_update` | 4 |
| 895 | wing of a double door | `swing_door_update` | 4 |
| 918 | hoverboard race girl | `hoverboard_girl_update` | 1 |
| 919 | Qwark's bouncer | `qwarks_bouncer_update` | 1 |
| 925 | shady salesman | `shady_salesman_update` | 1 |
| 982 | shark water | `shark_water_update` | 1 |
| 984 | television | `television_update` | 1 |
| 998 | taxi | `taxi_update_l05` | 5 |
| 1099 | Qwark's trailer | `qwarks_trailer_update` | 1 |
| 1139 | hoverboard ring | `hoverboard_ring_update` | 7 |
| 1140 | boost pad | none | 15 |
| 1347 | Helpdesk hints | `help_hints_update_l05` | 1 |
| 1511 | street lamp | `breakable_lamp_update` | 26 |
| 1550 | Infobot sparks | `infobot_sparks_update_l05` | 1 |

## Electric gate (838)

The model is a frame: two posts and a sill, 8 wide and 7 high (measured). The code draws the beams.

- On: once per frame, one gate draws for all gates of its group that are on (all 26 are in one group, measured):
  five beams, 1 apart in height, each with
  an inner and an outer layer. The colour pulses in 64 frames, each beam 72 degrees after the one below.
- The gates share one humming voice, which goes to the gate nearest the camera, within 64.
- When its button is pressed, it plays sound 1, loses its collision and stays off. Ten of the 26 have no button and
  stay on (measured).

Vars: `trigger` 0x00, `voice_slot` 0x04 (a pointer to the shared slot number).

## Doors

**Sliding door (843).** Eight doors of two leaves, one mirrored (measured). A leaf is 4 wide and 5 high. It stands 2
from the middle of a cuboid, slides out to 6, and then sinks 5.9 into the ground. Vars: velocity 0x00, cuboid 0x10,
trigger 0x14, distance 0x18, mirrored 0x1C.

**Latched door (893).** Two doors of two leaves, one of them turned over, 3 wide and 4 high, with a second joint that
turns by 34 degrees: a latch, a bar on a hinge that reaches the edge of the leaf (measured). Both hang on the same
button as the spray pipes (measured). One door is shut: the latch turns, bounces once, and the leaves slide 1.9 aside.
The other starts 2 aside and closes, then its latch turns. So the button opens the way on and shuts the other door
while the water comes (assumed). If the button's `command` is 2 already, the open door does not close, and the shut
one
opens as usual.
Vars: shut position 0x00, latch manipulator 0x10, upside_down 0x50, starts_open 0x54, trigger 0x58, slide speed 0x5C,
latch angle 0x60 and speed 0x64.

## Rising bridge (852 and 853)

Seven posts stand 2 apart in a line, each with two leaves, 3 long, that hinge at the post (measured). All wait 9 under
the place where they end. After the button, section by section and 20 frames apart, the posts rise; then the leaves
swing down flat. The section far from the button rises first; the leaves nearest the button swing first, after 180
frames, and the far ones after 300 (measured). If the button's `command` is 2, the bridge is up from the start. Post and
leaf share one update; it plays the post's sound near the top and the leaf's sound when it starts to swing.
Vars: trigger 0x00, rise_timer 0x04, swing_timer 0x08, top_z 0x0C, rise_speed 0x10, swing_speed 0x14.

## The sewer

**Spray pipes (855).** After the button, all seven of the group spray, each until its water patch stands above it.
The one nearest the camera has the sound. Once the mission is done they never start.
Vars: water_patch 0x04 (index into `rilgar_pool_draw_tiles`), trigger 0x08, voice_slot 0x0C, age 0x10. The word at 0x00
is a float that this code never reads.

**Water tiles.** `find_rilgar_water_tile_neighbors` finds the up to eight neighbours of a water tile, for
`WaterSurfaceUpdate`. Bug of the game: for the corners it tests x twice and never y, and swaps the signs of the
outer tests. A tile in the next or last column
then counts as a corner neighbour at any distance, and two of the four corners are never set. The copies of levels 7,
11, 12 and 13 are right. What it does to the waves was not looked at.

**Pipe grating (846).** A six-armed grating of 3.4 across. A hit from the hero, or one that hurts enemies, breaks
it: one hub (980), six pieces
(981) with flares, all flying away from the pipe, fading after 1 to 2 seconds in `flying_piece_update`. Its `command` is
saved, so it stays broken when the hero comes back.

**Fog zone (841).** Two volumes set the fog: one gives the sewer its own, the other brings back the level's. A third,
between them, blends the water tint by how deep the hero is in it. While they are in the outer volume, the height of the
water over them is set to 500. This keeps the hero swimming in the pipe, which climbs from 16 to 44: above the water
that they dived into, the old height would let them fall out of the water (tested at height 45.5: with 44 they fall,
with 500 they swim on).
Vars: outside fog 0x00 to 0x0C, inside fog 0x10 to 0x1C, volumes in, out and tint.

**Drain cover (844).** A round cover, 2 across (measured).
1. Rests. When the hero is within 24 and 2 seconds are over, it goes up. Near the end of the wait it sprays harder.
2. Rises on a column of water, and hits enemies on it every 4 frames.
3. Hovers for 120 frames, half a unit up and down, 5 or 8 above its place (measured). The hero can stand on it; it
   tilts to their side.
4. Falls back, with a sound, and starts again.

A hero under it is hit. A hidden object of class 904, a square of 0.1, goes with it. It has no texture and no code reads it.
Vars: `MobyRide` 0x20, velocity 0x60, home 0x70, rise_height 0x80, hover_height 0x84, hover_frames 0x88, timer 0x8C,
tilt speeds 0x90, wobble angles 0x98 and steps 0xA0, sound 0xA8, marker 0xAC.

**The flood (831, group 14).** 36 objects are the water of the sewer, five of them for the same tile (measured). One of
them leads and has the number of the floor button.

1. The tiles wait at 15.2. The hero steps on a floor button within 10 of the leading tile, and the flood starts.
2. Only the leading tile counts; the others wait in state 3 and get its height. There are six stages, each with its
   own time and speed. In the first, of 103 ticks, the water does not rise yet; the next three last 689, 800 and 1300
   (measured). All 36 have the same height.
3. When the hero comes to a place near the end (211, 338, 25), once, and the water is already higher than
   `rilgar_flood_skip_height`, the last stage, the fastest, starts at once.
   Most likely that helps them (assumed): the place is in a tunnel with its ceiling at 27, so they are under water, and
   the next floors are at 35 and 39 (measured).
4. At 44 the flood is done. A tile under the water of its place is removed. If the mission was done before, it starts
   so.

A hero who drowned in it twice or more gets a slower flood: every stage 1/70 longer for each time after the first, at
most 1.4 times.

A tile is drawn only while the water stands between its low and its high height, so the water goes up in steps from
one part of the sewer to the next. After the mission, one more tile (46) stands full (measured).

## Pools of the Hydrodisplacer (831 and 341)

Three pools (groups 4, 12 and 13), 4.5 deep. Groups 4 and 13 start full, 12 empty (measured).
An Insta-Faucet has the number of one tile of its pool. The two talk through the `command` of that tile:

| `command` | From | Meaning |
|---|---|---|
| 1 | water | it is low |
| 2 | water | it is high |
| 4 | Hydrodisplacer | rise |
| 8 | Hydrodisplacer | sink |

The whole group moves together. A hero who swims in it goes up with the water; PAL 1.00 and NTSC-U do not do this, and
they do not stop the water in scenes either.
Vars of a tile: high_z 0x00, low_z 0x04, starts_high 0x08, floods 0x0C, button 0x10, tile 0x14, timer 0x18,
z_velocity 0x20, moves 0x24. Tile 0 sets up and draws all 48.

## Sharkigator (35)

Four swim round their paths and never attack. They dive when a hero swims within 8 of them. The fifth is the ambusher
(measured). It is hidden until the hero has swum at the surface of its water for 3 seconds, or 10 inside of path 50.
Then it comes up under them, takes them, falls back into the water, and they start again (`count_hero_death`). The camera
stays where it is.
Vars: `MobyBlocks` 0x00, `MobyTargetInfo` 0x20, path 0x60, is_ambusher 0x64, path_point 0x68, timers 0x6C and 0x7C,
turn_velocity 0x70, water_z 0x74, z_velocity 0x78.

## Scenery ships (79)

The traffic: 30 ships in one group on one path of 300 points (measured). Each has three engines with a glow and a trail,
an upright ribbon of 5 pieces, 16 with the cheat for long trails. It has no collision where x or y is below 8. One ship
asks for the drawing of all, once a frame. They stand still while the camera is below 55, in the sewer. A ship that is
hit flies on as three pieces of class 1838, which fall.

## Extermibot (623)

A small robot with a spray gun. It walks to its target, aims, and sprays from close by.

- It sees the hero, a Decoy or a Morph-o-Ray chicken within 12 to 48 (measured), inside of its own path. It does not
  cross its edge path.
- A Taunter makes it see 20 further for 3 to 4 seconds. With no target even so, it walks straight to the hero, not to
  the Taunter, until that time is over or its edge stops it.
- Some hunt a group of small amoeboids too (measured), the nearest within 120, wherever it is. Burst ones still count.
- Thrown, it chases on where it lands. With no way home from there it explodes.
- Many wait until a floor button is pressed or the hero comes into a volume (measured).
- The O2 Mask protects the hero from its spray.

States: 0 starts, 1 stands, 2 wanders, 4 chases, 5 stops at the edge, 6 walks to its target while taunted, 7 aims, 8
strikes, 9 rests, 10 goes home, 11 is thrown, 12 hidden, 14 dies, 15 waits for the button or the hero. Nothing starts
13, and none is placed so that it uses 12 (measured).

## Extermitank (625)

Drives along its path, and back at the end of one that is not a ring. Its turret turns to the hero within 16. It sprays
while they are within 20, less than 4 higher or lower, in its zone, and nothing stands between them. It has a health of 6.
The wrench does not hurt it.

- The treads are objects of their own, 872 right and 873 left (measured), and roll as it drives and turns.
- One spray particle of every eighth frame can hurt. The O2 Mask protects from them.
- Destroyed, it makes three explosions and eight pieces. A Morph-o-Ray makes it go away without them.
- Bug of the game: a hit that counts with a damage of 0 destroys it. This happens when the same bomb or strong shot hits
  it again within 30 ticks.
- A Taunter turns it round when the hero is behind it. Its sight then goes down from 20 to 14 for 4 seconds; the test
  of the timer is the wrong way round, a bug of the game (assumed). An Extermibot sees further then.

Vars: `MobyBlocks` 0x000, `MobyTargetInfo` 0x020, `ColorFade` 0x060, `MobyWalk` 0x070, `PathWalk` 0x0C0, manipulators
of the turret 0x0F0 and the barrel 0x130, sight 0x174, taunt_timer 0x178, treads 0x184 and 0x188, zone 0x190,
turret_yaw 0x194, barrel_pitch 0x198, sprays[8] 0x1A0.

## Hoverboard racers (717) and small amoeboids (133)

The four racers are hidden until the hero is on the hoverboard. Each has its own start path, then goes round path 37.
The w of a point there is the number of a branch that starts at it: 38 to 41 (measured). A racer takes it 99 times out
of 100. On a branch, w 1 is where the jump starts and w 2 where it lands.

- For the first 700 ticks of the race they go 3 faster.
- Speed: 17 per second, and 1.55 more for each number from 0 to 3; with a boost 24. All get 3 seconds of boost at the
  start, and more from the boost pads.
- A racer in front of the hero slows down by 1.5, one behind them goes 1 faster.
- An easier race for a hero without the Zoomerator: from the fifth finished one on, each makes them 1% slower, down to
  77%.
- In a jump long enough they do one of four tricks.
- They break crates in their way.

Vars: `JointTurn` body 0x000, waist 0x080, chest 0x100 and head 0x180 (measured in the model), place 0x200, landing
0x210, paths 0x220 to 0x234, speeds 0x238 to 0x240, path 0x244, z_velocity 0x24C, number 0x250, path_point 0x258,
boost_timer 0x25A, board 0x268, jump_frames 0x26C, trick 0x272, landing_point 0x27C.

The small amoeboids wander on the race course. One second of boost for the hero who drives over one. It comes back when
they are 48 away.

## Floating platforms (810) and boxes (812)

A platform rocks around two axes. A box keeps its place on the platform it stands on, if it has one, and rocks along.
Both have a `MobyRide` at 0x20, so the hero does the same.

## Lift (877)

The hero stands on the middle (0.5) of the lift while its button glows: grey when ready, green when pressed.

- After a ride it can be pressed again once they have stepped off the button and half a second is over.
- With the hero: the camera fades to a place behind the lift, then it goes. During the ride a ring of 3.5 around it is
  the path they may not leave (`hero_path_constrain_pending`). When they step off, the camera
  is let go.
- Without them: when they stand on the other floor, 5 to 32 away, the lift comes by itself, faster.
- It turns on the way from its own angle to that of a cuboid.

States: 0 set up, 1 camera, 2 up, 3 down, 4 waits at the top, 5 waits at the bottom, 6 and 7 arrived with the hero on
it. `command`: the state after the camera; then `LIFT_WITH_HERO` 1 or `LIFT_WITHOUT_HERO` 0.
Vars: `MobyRide` 0x20, top 0x60, bottom 0x64, barrier_path 0x68, top_pose 0x6C, progress 0x70 (0 to 1), sound 0x74,
fade 0x78, timer 0x7C, glow phase 0x80, base_yaw 0x84, speed 0x88.

## Taxi (998)

One taxi waits at each of five stops: docks, downtown, the ship, Qwark, the raceway. All five have the same vars
(measured).

1. The hero stands on the seat and presses Triangle.
2. The taxi at the end stop hides (state 2).
3. The taxi goes to the start of its path, follows it, and goes on to the stop. They cannot jump off.
4. The hidden taxi is moved to the stop that is now free (`move_hidden_taxi_to_free_stop`), and shows again. It finds
   its new start_stop from its place; the taxi that landed gets its own from end_stop.

Paths: docks and downtown go to each other. Qwark and the raceway go to the ship. From the ship it goes to the raceway
once mission 1 of the level is done, else to Qwark. The taxi at the ship comes only after mission 1 or 3 (measured).
Vars: `MobyRide` 0x20, position 0x60 and rotation 0x70 without the wobble, stop[5] 0x80 (cuboids), route[6] 0x94
(paths), path 0xAC,
voice 0xB2, start_stop 0xB4, end_stop 0xB6, missions 0xB8 and 0xBC, blend or place on the path 0xC0, its speed 0xC4,
three wobble phases (height 0xC8, pitch 0xCC, roll 0xD0), path speed 0xD4 and acceleration 0xD8, barrier path 0xDC
(seven points round the hero in
flight). 0xB0 is only set to -1.
Bug of the game: a taxi with no stop near would read the word before stop[]. None is placed so (measured).

## Hoverboard race girl (918)

Talk steps: 0 first talk, 1 the hero needs the hoverboard, 2 she offers the race, 3 the race starts, 4 they have won.
If either of two talks on Aridia was not had, scene 13 takes the place of the first one.

- Step 3 puts the hero at the start, with the race music. If they die, they come back beside her.
- `command` 1, from the end of the race: they came first and have no Zoomerator yet. She talks (step 4), gives it, tells
  of the skill point if they got it (the race in at most 96 seconds, 95 at 60 Hz), and the game saves.
- `command` 3, from the box after a race: they race again. It asks for the music of the level, not of the race: a bug of
  the game (tested: the first race changes to track 2, a race again stays at track 0).
- `command` 2: they are put beside her and the music ends. Who sends it was not found.

She looks at the hero when they move near her, else around. A secret: each high jump in front of her (within 15, in 70
degrees) raises a count up to 20, and crouching lowers it. The count scales two joints, in scenes too.
Vars: `DialogState` 0x00, `JointTurn` joints[4] 0x40 (head, waist, and the two that grow; measured in the
model), idle_timer 0x244, look timers 0x248 and 0x24C, look_target
0x250, growth_count 0x260.

Versions: PAL 1.00 has no test for the Visibomb view before a talk and does not lock items at the start of the race.

## Bouncer (919), salesman (925), trailer (1099), television (984)

- The bouncer sells the way to Qwark. After the last scene (step 5) he opens Umbris, the game saves and he goes. He is
  not there once Umbris is open.
- The salesman sells the RYNO. Step 3 is the sale, for 150,000 bolts. Step 4 is for a hero who has it, but not from this
  playthrough (`DIALOG_NEEDS_ITEM_NOT_USED`): "To get R.Y.N.O. again", for nothing (measured). He is not there once the hero
  has it.
- Both look at the hero while they move within 8 and in front of them, and for 2 seconds after.
- The trailer and the television are hidden in scenes. The television floats up and down by 1.

Vars of both men: `DialogState` 0x00, `JointTurn` head 0x40 and waist 0xC0 (measured in the models), then timers and
the point they look at.

## Sea (879) and shark water (982)

The sea moves by 0.25 around 59.5, and around 61.5 while the hero is on the hoverboard. It is not drawn while the
camera is in one of three volumes (measured).

The shark water is a volume. In it the hero cannot dive (`dive_lockout`), and their place, at the height of the sea,
goes
to `shark_water_place`. Matched code reads only the height, in the sharkigator. Nothing found reads
`hero_in_shark_water`.

## Helpdesk hints (1347)

One hidden object that asks for texts. `help_records` counts what the hero was told or did.

| Hint | When |
|---|---|
| `HELP_DIVE_AND_RISE` | 6 seconds at the surface in a volume, not told in this level |
| `HELP_MAP_WHEN_LOST` | in a volume, when the hero was in no level that has its map for an hour; the row counts each frame in such a level, not the looks at the map |
| `HELP_RISE_QUICKLY`, `HELP_HOLD_TO_RISE` | in the first second of the level, after they drowned |
| `HELP_NEED_HYDRODISPLACER_RILGAR` | at the Insta-Faucets without the Hydrodisplacer; again when they were away for 8 to 18 seconds (7 to 22 at 50 Hz) |
| `HELP_HYDRODISPLACER_FAUCETS` | there, with it, from the second visit on, until they use it |
| `HELP_BUY_WEAPONS` | in a volume, after three deaths in the mission, at most twice |
| `HELP_ZOOMERATOR_TURBO` | on the hoverboard with the Zoomerator |
| `HELP_STRETCH_JUMP_RILGAR` | they fell into the water twice at a gap, and never did the stretch jump there |
| `HELP_AIM_BLASTER` | in a volume, with 20 shots for the Blaster, never looked around |

Bug of the game: `HELP_BUY_WEAPONS` tells of better weapons than the wrench. It should wait 5 minutes after the hero
used the Bomb Glove, Blaster, Pyrocitor, Mine Glove or Glove of Doom. But this code reads their rows in a table that
starts 20 rows after `item_usage`, where all uses are counted (measured in the level's code). So using a weapon does
not hold the hint back.

It also presses one floor button for the hero when two missions are done and they come back: by loading, or on a taxi
or a
floor button.

## Infobot sparks (1550)

In scenes 10 and 11 it makes glowing particles at the Infobot actor (`spawn_infobot_glow`).

## Spatial trigger (258)

An unseen object that switches others when the hero or the camera comes into its place or leaves it. The place is a
radius round the trigger, the outline of a path, or up to six volumes; one of them is enough. It can switch 12 groups
and 11 single objects.

| Var | Offset | 1 | -1 | 0 |
|---|---|---|---|---|
| `updates` | 0x7C | they run while the target is inside | while it is outside | not touched |
| `shows` | 0x7D | they are drawn inside | outside | not touched |
| `collides` | 0x7F | they have a collision inside | outside | not touched |

`by_camera` 0x7E: tests the camera, not the hero. All three in Rilgar test the camera with a path and switch all
three things on inside (measured). That saves the time for objects that cannot be seen (assumed).
Four classes are never hidden (902, 942, 1263, 1393). The first three are not stopped when the target goes outside, but
with `updates` -1 they are stopped inside like all others.
Other vars: path 0x00, radius 0x04 (0 or below: none), volumes 0x08, groups 0x20, mobys 0x50. `command` is 1 inside.

## Insta-Faucet (341)

The pad for the Hydrodisplacer, one for each of three pools (measured). While the hero stands on it, it pulses once a
second: green with the Hydrodisplacer in their hand, red without it. Its valve turns when the pool has got to its other
level: the pool's `command` has bit 1 when it is low and bit 2 when it is high. It waits until the hero stops using
the Hydrodisplacer. Their code tells the pool to rise or sink.
Vars: water 0x00 (the pool's number), two cuboids for the camera 0x04 and 0x08, pulse 0x18 and 0x1C.

## Floor button (830)

Pressed when the hero stands on it, and nothing lets it out again. It does not move. Until then it blinks grey once
a second; pressed it is green. Its
`command` is 1 when they press it now, 2 when it was pressed from the start. That is so when it was pressed before, or,
with `pressed_by_mission`, when its mission is done.
When the hero dies, a button stays pressed if it has no mission, or if its mission got done since the level was loaded.
Four records decide it at the start, or are written by the press:

| Record | Written | Read by the button |
|---|---|---|
| `mobys.killed` of the current state | by every press | no |
| `mobys.killed` of the checkpoint | by the press in the two cases above; by `set_checkpoint` | yes |
| `level_moby_killed`, in the saved game | by `set_checkpoint` | yes |
| `saved_mission_state`, in the saved game | when the mission is done | only with `pressed_by_mission` |

`set_checkpoint` copies from the first record, but leaves out what belongs to a mission that is not done.

It opens by itself only a path that is a wall for enemies: every point whose w is `wall_mark` gets w 0. A piece
between two such points is no wall. Two buttons share path 32 with the marks 1 and 2 (measured).
Vars: wall_path 0x00, wall_mark 0x04, pressed_by_mission 0x08, glow phase 0x0C.

## Double doors (895)

Two doors with two wings each (measured). A wing stands 90 degrees from its middle angle until its floor button is pressed. Then it turns
to 40 degrees, with a sound, and stays so. The button's `command` also counts when it was pressed before the level was
loaded, so the door then opens at the start.
States (`SWING_DOOR_*`): 0 STARTS, 1 IS_SHUT, 2 OPENS. Vars: is_mirrored 0x00, velocity 0x04, button 0x08, middle angle
0x0C.

## Lamps and flying pieces

**Searchlight (823).** Hangs 117 above zero (measured), turns 30 degrees to both sides and tilts between 0 and 60
degrees, each with its own random speed. It only decorates: nothing
tests whether the light falls on the hero. Its beam is ten pairs of quads that get wider and fade out. Vars:
manipulator 0x00, base yaw 0x40, phases 0x44 and 0x48, steps 0x4C and 0x50.

**Street lamp (1511).** Its light is full within 32 of the camera and out from 48 on. A blast (a hit
with the bit 0x800000) breaks it anywhere; any other hit, also of the wrench, only within 0.8 of its head, which is 4
above its foot. It leaves a stump (1514) and three pieces (1517,
and 1518 twice), its bolts and a cloud of lights. Vars: light alpha 0x60, colour of the model 0x64, flickers 0x67 (0
for all, measured), colour of the light 0x6C, its largest alpha 0x6F, its size 0x70.

**Flying pieces.** `launch_flying_piece` sends a piece of something broken on its way and
`flying_piece_update` moves it, for the pipe gratings (980, 981) and for pieces in Batalia. It has nothing to do with a
gun. At the first bounce, or when its time is over, the piece fades out in 20 frames. The caller
sets the radius. The moby that broke is given too, but not used, so the piece can bounce off it.

## Hoverboard (439)

The hero gets on when they come within 5.5. From then on their own code moves the board; `hoverboard_update` only makes
the sparks and brings the board home when they get off. The sparks come also while
the board waits. `command`: 0 glides, 1 boosts (more sparks), 2 crashed or fell
into water (none). Their code sets it each frame.

The race is in `src/overlays/shared/hero_gadget_use.c`:

- Three laps along path 34; path 35 has the places to come back at (measured).
- Whoever comes in first without having the Zoomerator gets it from the race girl.
- 180 frames the wrong way put them back on the course.
- Four other racers, Skid McMarx and three of his class (717) (measured). Kalebo III has five.

**Rings (1139) and boost pads (1140).** Both give 180 frames of boost and then rest for 60. A ring has no model to
see: three lights a frame circle it while the hero rides. For the other racers `boost_racer_at_rings_and_pads`
adds 120 frames, after the first three seconds of the race. As the rest is only 60 frames, two that are near each other
add up.

**Rockets.** Only Kalebo III has them (measured). `create_rocket_1475_moby` makes one; it flies for up to 300 frames.

Bug of the game: the sparks should fly apart at random, but the line that works that out is overwritten by the next
one.

Vars: race_path 0x20, respawn_path 0x24, prize_giver 0x28, racers 0x2C, their number 0x40, groups of rings 0x44, pads
0x48 and rockets 0x4C, keep_place 0x50.

## Hoverboard camera (id 8)

It follows a point 0.7 above the hero: 5.7 behind and 1.4 above, and looks 0.5 higher than that point (measured, the
same in Kalebo III). There are three more such values for the air, which are the same numbers (measured).

- It never goes with them under a height of 67.2, or 62.4 near one place; 77.5 in Kalebo III. It still looks at them.
- When it bumps into something on its way, it goes to the height where it is free.
- Behind the hero, also in a jump, the view turns a little to the side the board points to. It does not during tricks,
  nor while the camera faces 60 degrees or more away from the target.
- When they fly up from a steep ramp, it swings to a place 5 above them, until they land.

The functions, in their order in a frame: `update_hoverboard_camera_target` (the point), then
`update_hoverboard_camera`, which calls `update_hoverboard_camera_overhead` for the ramps.
The table `camera_types` calls them, and
`start_hoverboard_camera` when the camera becomes the current one. Structs: `HoverboardCameraInfo` and
`HoverboardCameraState` in
`include/structs/camera.h`.

## Unknown

- Who sends `command` 2 to the race girl.
- The use of the word at 0x00 of the spray pipes. No code reads it.
- What class 942 is, which a spatial trigger never hides.

Water tile 47 has no collision of its own because the level has a water surface at the same place and height, 61.2
(measured).
