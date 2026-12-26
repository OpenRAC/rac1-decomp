# Kalebo III's objects

Level 16, the home of Gadgetron. The objects are in two files:

- `src/overlays/l16_kalebo3/test_dummies_and_conveyors.c`: the grindrails, the test dummies and their rooms, the
  Helpdesk lady, the taxis, the MineBots and the chompers.
- `src/overlays/l16_kalebo3/gadgetron_ceo_and_env_maps.c`: the Gadgetron CEO, the traffic, the lift and the shine.

The hoverboard, its rings and its camera are the ones of [Rilgar](rilgar.md), in
`src/overlays/shared/trigger_switches_and_hoverboard.c`. The hero's own part is in the `hero_*` files of the level.

Where facts come from: all without a tag is read from the C; **(data)** was read from the placed mobys of PAL v2.00;
**(assumed)** is a guess that fits. **(tested)** seen in the [running game](testing_in_game.md). Times are in [ticks](README.md#words). `Moby.command` is how mobys talk to each other. A mission is done when its byte in `saved_mission_state`
is 255.

| Class | Object | Update | Placed (data) |
|---|---|---|---|
| 257 | obstacle of a grindrail | `rail_obstacle_update` | 21 |
| 281 | bomb of a test dummy | `test_dummy_bomb_update` | made by code |
| 470 | rocket to pick up in the race | `rocket_pickup_update` | 8 |
| 471 | plate of a conveyor belt | `conveyor_belt_471_update` | 37 |
| 541 | test dummy | `test_dummy_update` | 29 |
| 546 | wall button | `wall_button_update` | 6 |
| 552 | emitter of an electric barrier | `barrier_emitter_update` | 20 |
| 556 | test dummy on a hoverboard | `test_dummy_on_hoverboard_update` | 5 |
| 647 | half of a sliding door | `sliding_door_update_l16` | 16 |
| 650 | door of a test dummy | `test_dummy_door_update` | 29 |
| 654 | room of test dummies | `dummy_room_update` | 4 |
| 800 | something that breaks | `breakable_prop_update_l16` | 13 |
| 1377 | Helpdesk lady | `help_desk_lady_update` | 1 |
| 1387 | blocker of a wall button | `wall_button_blocker_update` | 4 |
| 1401 | MineBot | `minebot_update_l16` | 14 |
| 1410 | taxi | `taxi_update_l16` | 2 |
| 1439, 1441 | gate over a grindrail | `grindrail_gate_update`, `small_grindrail_gate_update` | 3, 3 |
| 1442 | button beside a grindrail | `grindrail_button_update` | 3 |
| 1445 | chomper | `chomper_update` | 52 |
| 1455 | Gadgetron CEO | `gadgetron_ceo_update` | 1 |
| 1475 | rocket of the race | `race_rocket_update` | made by code |
| 1561 | skill point of the grindrail | `grindrail_skill_point_update` | 1 |
| 1667 to 1671 | flying car | `flying_car_update_l16` | 18 each |
| 1812 | sparks of scene 0 | `scene_engine_sparks_update` | 1 |
| 1826 | lift platform | `ring_lift_update` | 2 |
| 1891 | Gadgetron sign | `gadgetron_sign_update` | 2 |
| 1923 | brings chickens back | `chicken_relocator_update` | 1 |
| 1943, 1947, 1948, 1953 | shine | `reflection_mesh_*_update` | 1 each |
| 1952 | shine | `draw_only_moby_update` (shared) | 1 |

Many functions have names from before it was known what they do; this table says what they are.

## What the hero does here

The order of the first two is not fixed by the code.

1. The Helpdesk lady has a scene, gives the Map-O-Matic, and the game is saved. Then the second taxi shows too.
2. On the grindrails the hero passes obstacles, mines, gates and buttons.
3. In the test area they beat the rooms of test dummies.
4. The CEO offers the hoverboard race. The winner gets the Hologuise, in a scene with a film.

Six bytes of `gSpecialItems` keep what was done, as `struct Kalebo3Done`: the Helpdesk was entered, the hero was on a
grindrail, and one byte for each dummy room.

Skill points: 25, ride the grindrail without running into something; 26, at least 4500 points in the race.

## Grindrails

**Obstacle (257).** Starts when the hero on the rail comes into its cuboid, goes along its path once, and hides. It is
back when the hero has left the rail. 20 have a path, one is a leftover (data).

**MineBot (1401).** `MineBotMode`: brings a mine and puts it on the rail in front of the hero, again and again; flies in
and stays; or stays where it is. A hit makes it fall and explode. It is the MineBot of
`src/overlays/l14_oltanis/bolt_thief_and_path_cameras.c` with a mine. States: 0 starts, then hovers, hides, arrives,
flies in, flies out, is hit (`MineBotState`).

**Gates (1439, 1441) and buttons (1442).** A gate is on for 600 ticks (data) after the hero went through it. A button is
pressed when the hero passes and leans out to its side, or by a weapon, and stays pressed. `Moby.command` is 1 while
they are on; when all of a group are on, `grindrail_barrier_update` (shared) takes a barrier off the rail.

**Skill point (1561).** The hero has to ride through one cuboid and reach the next (67 and 68, data) without a
collision. Bug of the game: only a collision stops it, so leaving the rail and going there on foot counts too (tested).

## Test dummies

**Rooms (654).** Four, three of them with a camera on a rail (data). The hero comes in: the doors shut, the dummies come
out, and the camera follows as far along its rail as the hero is along the room. When none is left the room is done, the
doors open, and a byte of `gSpecialItems` is set (114 to 117). The map shows the room from
then on (`map_filter_l16_*`).

**Test dummy (541).** Comes out of its door (650), which goes up by 3 for it. `TestDummyKind` is what it holds:

| Kind | Attack |
|---|---|
| throws bombs | works out how steeply to throw so that the bomb (281) lands on the target |
| charges | runs up and down its path and hits who is in the way |
| sprays fire | walks to the next point of its path, turns to the target and sprays |

States (`TestDummyState`): starts, waits, comes out, goes to its place and throws, runs and turns, goes to its point and
sprays, is hit, bursts, falls. When one bursts, or is a chicken now, `lives` more come one after the other.

**Wall button (546), barrier (552) and blocker (1387).** The barrier is drawn between emitters of a group at the same
height. What stops the hero is the unseen blocker. A hit on the button turns both off, for 3 or 5 seconds (data) or for
good. The glow blinks in the last one and a half seconds.

**Sliding doors (647).** Two halves each. Other mobys open and shut them by group.

## Conveyor belt (471)

A belt is a group of plates, and one of them works for all (data). It runs away from the end where the hero came to it
last. It gives each plate the step by which it carries what stands on it.

## Chomper (1445)

A trap with teeth that runs. It waits at its home, goes for the hero, a Decoy or a chicken within 16 that is in its
area, bites, and goes home. Any hit throws it off, and the Suck Cannon can take it. States: 0 starts, 1 waits, 4 runs, 5
bites, 6 goes home, 7 in the Suck Cannon, 8 is hit (`ChomperState`). Nothing sets 2 and 3.

## Taxis (1410)

Two taxis between three stops: Helpdesk, lobby and ship. The machine is the one of `taxi_update_l05` in Rilgar. The hero
presses Triangle; while it flies, a barrier of 7 points keeps them on it. The taxi that stands at the goal hides, and
then appears where the flight began, so there is one at two of the three stops. From the Helpdesk it goes to the lobby
and back, from the ship to the lobby. No route goes to the ship. Before the hero has the Map-O-Matic only the taxi at
the ship shows.

## The CEO (1455) and the hoverboard race

The CEO waits, talks, and has the race (`CeoState`). The talk has steps: 2 offers the race, 3 starts it, 4 gives the
prize. `Moby.command` comes from the race: 1 the hero has won and has no Hologuise yet, 3 they want to race again. 2 is
handled, but nothing found sends it. Without the Hoverboard there is a hint for it when the hero comes back after 18
seconds or more.

For the race the crates of the track appear, the traffic is hidden, the race music plays, and the hero may fall lower
before it is deadly. After it all of that is put back.

- Track, rings (1139), boost pads (1140) and the board (439): as in [Rilgar](rilgar.md).
- **Rocket (470).** Gives one shot, up to 3. It should work again after 300 ticks, but that is too much for the byte
  that counts (bug of the game): at 60 Hz it takes 44 frames.
  At 50 Hz the 250 frames fit. The shot is moby 1475: after 7 ticks it
  turns to a racer.
- **Test dummies on hoverboards (556).** Five racers. They go round a path and take 69 of 100 branches. They are slower
  while ahead of the hero and faster behind them, do tricks in long jumps, and get 120 ticks of boost from rings and
  pads. A rocket bursts one, for 250 points, and it is back after 240 ticks. After the sixth race they are slower by
  0.8% each time, down to 80%, until the hero has the Hologuise.

## Other things

- **Traffic (1667 to 1671).** 90 cars in 6 groups, each group on its path (data). A car goes 5 to 15 points of its path
  per second and keeps a distance to the next one. A car nobody sees is put forward when the way ahead is long. Those of
  an even class have a sound, the others a trail.
- **Lift platform (1826).** Goes to the other end when the hero steps on it, and comes when they stand at the other end.
  Rings of light turn along the shaft. The same as `ElevatorUpdate` of Aridia (`src/overlays/l02_aridia/sand_shark.c`).
- **Chickens (1923).** Every 3 to 6 seconds a teleporter (1192) lets a chicken of its group out again if one is gone.
- **Shine.** Meshes with a picture that moves with the camera, on windows and metal. 1943
  and 1953 have the same code with their own meshes.
- **Something that breaks (800).** One hit: its bolts and two pieces.
