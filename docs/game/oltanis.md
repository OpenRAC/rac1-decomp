# Oltanis

Level 14: a city in a thunderstorm. All of its own objects, in three files:

- `src/overlays/l14_oltanis/wind_lightning_and_taxi.c`: the storm, the shuttles, the lift and the taxi, Qwark, the
  fighters. `ribbon_effects.c` moves the electricity across the rails, in a file of its own for its compiler options.
  `glow_quad_particles.c` makes sparks in scene 0.
- `src/overlays/l14_oltanis/heavy_interceptor_and_turrets.c`: the searchlights and their turrets, the hovertanks, the
  robots of the grind race, the platforms.
- `src/overlays/l14_oltanis/bolt_thief_and_path_cameras.c`: the MineBots, Sam, the Morph-o-Ray, the buttons and what
  they start, the flying cars, the cameras of the race.

Where facts come from: **(code)** read from the C, and so is all without a tag; **(data)** read from the placed mobys of
PAL v2.00; **(assumed)** a guess that fits. Nothing was tested in a running game.
The numbers of paths, cuboids, groups and checkpoints, and all places, are (data) too.

Times are in [ticks](README.md#words). Lengths are in metres. `#352` is the number of a
placed moby. A path or cuboid is given by its number in the level.

| Class | Object | Update | Placed |
|---|---|---|---|
| 8 | heavy interceptor, a flying searchlight | `blarg_heavy_interceptor_update` | 11 |
| 28 | Scoutbot | shared code | 21 |
| 30 | machine-gun turret | `machinegun_turret_update` | 27 |
| 31 | hovertank | `hovertank_update` | 4 |
| 81 | burning piece of a hovertank | `hovertank_piece_update` | made by code |
| 211 | robot on the grind rails | `rail_racer_update` | 3 |
| 309 | tilting platform | `tilting_platform_update` | 4 |
| 386 | electricity across the rails | `rail_electricity_update` | 6 |
| 557 | shuttle with a Swingshot target | `swing_shuttle_update_l14` | 4 |
| 610 | wind | `wind_control_update` | 4 |
| 643 | mine that goes round a path | `looping_path_mine_update` | 5 |
| 681 | bolt of the turret | `flying_bolt_update` | made by code |
| 684 | lightning, and the first scene | `path_lightning_controller_update` | 1 |
| 685 | lift | `city_lift_update` | 1 |
| 712 | taxi | `taxi_update_l14` | 1 |
| 851 | Qwark, who sells the PDA | `qwark_oltanis_update` | 1 |
| 903 | platform on a path | `path_platform_update_l14` | 2 |
| 908 | fighter | `enemy_fighter_update` | 5 |
| 921, 922 | fighter that destroys the statue, its rocket | `statue_fighter_update`, `statue_rocket_update` | 1, 1 |
| 923 | MineBot | `minebot_update_l14` | 2 |
| 924 | Sam | `sam_update` | 1 |
| 1193 | bomb of the hovertank | `tank_bomb_update` | made by code |
| 1260 | grid of light far below the city | `textured_grid_update_l14` | 1 |
| 1352 | keeps the Swingshot targets down | `swing_targets_lift_update` | 1 |
| 1354 | the Morph-o-Ray | `morphoray_pickup_update` | 1 |
| 1395, 1397 | unfolding column, one of its pieces | `unfolding_column_update`, `unfolding_column_piece_update` | 1, 6 |
| 1416 | button on the floor | `floor_button_update_l14` | 2 |
| 1417 | flying car with a Swingshot target | `flying_car_update` | 8 |
| 1418 | 19 textured effects | `level_effects_update` | 1 |
| 1559 | a skill point | `street_light_skill_point_update` | 1 |

## The way through the level

1. The ship lands at (245, 203, 40). Scene 0 plays once. Clank's packs do not work here: the lightning controller turns
   them off (`pack_disabled`).
2. **To Sam**, for the infobot of Quartu. Sam stands at (203, 192, 50), above the ship. The unfolding column at
   (214, 202, 50) is near them, with its own button.
3. **To the Morph-o-Ray**, at (311, 102, 69), over the grind rails with three robots behind the hero.
4. **To Qwark**, who sells the Gadgetron PDA high above the upper city, at (268, 129, 74). The lift goes there after the
   hero has been near him for the first time.
5. When the first three missions are done and the hero is back near the ship, a fighter destroys the statue there. The
   button under it lifts the Swingshot targets.

The order of 2, 3 and 4 is free as far as the code goes (assumed: gadgets of other planets may be needed).

## The storm

**Lightning (684).** In the visit in which the first scene plays, a flash comes 3 seconds after the last one has gone.
When the scene was seen before, the controller stops there, and there is no lightning. A flash takes a random one
of the first five points of path 93 that are in the picture, and strikes there from a height of 350. A flash has 40
points and three branches of 16, and lives 56 to 90 ticks. It is only to look at.

**Wind (610).** It pushes the hero who is in its cuboid, but only in the air or on ice, and not with Magneboots. The
four have cuboids 42, 43, 44 and 134 and push with 8, 8.5, 8.5 and 10 m/s (data). The push grows over `rise_ticks` and
ends over 30 ticks, or 15 for a hero who is not on ice or has Magneboots on. The dust shows an area that is twice as
long as the one that is set (BUG in `area_length`).

**Electricity (386).** Six bands at three places, two at each, across rails 4, 2 and 3 (data). They work only while the
hero grinds on one of these rails or is near, and kill in cuboids 5, 6 and 7. So the hero has to change rails (assumed).

## Getting around

**Lift (685).** From (221, 190, 49) to the upper city (205, 153, 64) on path 94, or to Qwark (273, 132, 83) on path 100.
It goes when the hero steps on it. It comes to another end when the hero walks into its call cuboid there (166, 165,
164). The hero cannot walk off during the ride. US and PAL v1.00 also start when the hero is not upright.

**Taxi (712).** From the ship to the upper city and back, on Triangle; it can be called from cuboids 161, 160 and 159
too. It knows a third stop at (242, 243, 56), but two of its numbers look mixed up (BUG, assumed). The taxis of Rilgar
have the same code (`taxi_update_l05`).

**Shuttles (557).** Four, on paths 36 to 39, each with a Swingshot target under it. While the hero hangs on, the shuttle
goes slower: down in 60 ticks, back to normal in 90. BUG: catching it again while it speeds up lets it jump to its
normal speed.

**Flying cars (1417).** Eight cars with a target 3 m below, hidden until the hero is in their cuboid. 9.5 or 12 m/s
(data). One that was shot down or is at the end of its path is back after 500 ticks, hidden until
the hero is in the cuboid again. For 30 ticks a target that the hero has
let go of can only be used from within 2 m.

**Platforms (903).** #2 goes between (247, 181, 48) and (235, 198, 40) in 4 seconds and a little, #3 between (118, 342,
40) and (167, 347, 48) in 6 (data). They go when the hero steps on, or to the end that is nearer to the hero. #3 needs
power: the hero has to have been in cuboid 150 once; that is saved.

**Tilting platforms (309).** They lean up to 10 degrees to where the hero stands or hangs.

**Swingshot targets and buttons (1352, 1416).** The targets of group 33 wait hidden, 20 m too low, until button #512 is
pressed. Then they come up in 2 seconds, with a camera. The button lies under the statue. Both are saved.

**Unfolding column (1395).** Button #513. Its six pieces turn by 90 degrees one after the other, 15 ticks each, from the
top. Then the whole thing tips over its foot by half a turn in 2 seconds, and the hero can hang from the edges.

## Enemies

**Heavy interceptors (8).** Ten searchlights; an eleventh, #5, only draws the light of the group. They fly their patrol
path, while the light runs along their aim path. When the light touches the hero, a decoy or a chicken, the interceptor
wakes its group of turrets and follows for 2 seconds. Then it flees along its flee path, until it can send the turrets
down again. Its siren turns while it follows and flees. A hit on its patrol, or its end, wakes the turrets too.

**Turrets (30).** 27 in groups. Most sleep until an interceptor wakes them; nine are up from the start (data). A turret
shoots while a target within 34 m is in its wake cuboid, and 2 seconds more. It does not aim: it swings to and fro
along its sweep cuboid. A shot every fourth frame: in PAL 12.5 a
second, in NTSC 15 (BUG: not scaled). After 5 seconds without a target it may go down. Its bolts fly 30 m and pass
through Scoutbots.

**Hovertanks (31).** Four, with 7 health (data). While a target is in its bound path, the tank comes in on its intro
path, hovers, and throws a row of bombs, with 3 seconds between two rows. When the target is within 10 m it crosses to
its other place. Without a target it leaves and hides. A bomb bounces three times, rolls, glows red, and explodes on
time or at a touch. A tank that is destroyed becomes burning pieces (81), which explode near the hero.

**Path mines (643).** Five, 6 m/s. They explode at a touch. Shot, they explode without damage.

**Fighters (908).** Five. One hit by a blast or a weapon of the hero destroys them; they come back after 500 ticks.
Three of them shot down give skill point 24.

**MineBots (923).** #455 and #456 wait hidden for the hero in cuboids 101 and 102, bring a mine at 25 m/s, drop it, and
leave. Any hit kills one for good. Kalebo III has a copy of the code (moby 1401).

## The grind race

- Camera 20 flies along the rails first. Then camera 21 follows the hero.
- `start_rail_race` sends three robots (211) after the hero at once, one on each of the rails 3,
  4 and 2 (data). In camera 20 they came out one after the other, 120, 90 and 60 ticks after its start (data). They
  start 9 m behind and come up to 3 m ahead.
- Camera 21 also orders the shots, at three points of the way. At each the robot on the hero's own rail shoots at
  once; at the second one of the others follows after 80 ticks, at the third both, after 45 and 110. The gun goes up for
  30 ticks, then the beam is there for about 110.
- In cuboids 6, 7 and 5, at the end, the robots blow up.
- At the end lies the Morph-o-Ray (1354). Within a metre of it the hero has it: scene 6, the mission is done, the game
  is saved.

## Sam and Qwark

Both look at the hero who moves in front of them within 8 m, and else around at random; the code is nearly the same as
that of Rilgar's shady salesman.

**Sam (924)** talks as soon as the hero is near (cuboid 120, checkpoint 128). After scene 169 (data) the hero has the
infobot for Quartu, the game is saved, and Sam is gone. Sam is not there when Quartu is known already.

**Qwark (851)**: cuboid 86, checkpoint 127. After the first meeting that mission is done and the lift goes up to him.
When the hero has bought the PDA, the game is saved and Qwark is gone.

## The statue

`statue_fighter_update` waits until three missions, 0, 1 and 2 (data), are done and the hero stands on the ground
near the ship with the statue in the picture and nothing in between. Then a camera films the fighter: it fires at point
56 of path 103, and its rocket destroys the statue (#423) and itself. Below it is button #512.

## Skill points

| Number | For | Code |
|---|---|---|
| 23 | all 22 street lights (class 1511, group 38) are broken | `street_light_skill_point_update` |
| 24 | three fighters shot down | `enemy_fighter_update` |
