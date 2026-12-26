# Blarg Station: the warship, the shuttle and the scientist

The mobys of `src/overlays/l06_blarg/fred_and_commando.c` and `hangar_door_and_gas_vents.c` (level 6) and how they work together. The vars structs and the state enums named here are in those files. The Alien Queen and the alien snappers have [a page of their own](blarg_alien_queen.md).

Facts carry a tag. (seen in game code): read in the C. (measured): read from the PAL level data or the models. (assumed): not proven. Times in seconds are for 60 frames a second.

## The story in objects

1. The shuttle waits at the dock and offers a ride to the warship.
2. On the warship the hero kills the snappers around the red button. Its cover opens and they press it.
3. A view from outside shows explosions along the hull. The countdown of 45 seconds starts.
4. The hero runs back to the shuttle. The flight away shows the warship break apart.
5. The infobot waits at the end. It unlocks the next planet.
6. Fred, the scientist, sells the Grindboots. Once the warship is done and the hero has talked to him, the shuttle also flies from the dock to him.

All of this is (seen in game code), with the places from the level data (measured).

## Mission states

`saved_mission_state` holds a byte for each of the 16 missions of a level: 0 not done, 255 done (`mission_set_done`). The code stores nothing else, so the tests for "not 0" and "is 255" ask the same (seen in game code). Two missions matter here: the warship, done when the hero takes the infobot, and the scientist, done after his first talk.

## Shuttle (class 1109, 1 placed)

`ShuttleUpdate`, `struct ShuttleVars`. It knows three stops: 0 dock, 1 warship, 2 scientist. It offers one ride at a time:

| Route | From, to | Offered when |
|---|---|---|
| `ROUTE_DOCK_TO_WARSHIP` | dock to warship | the warship mission is not done |
| `ROUTE_WARSHIP_TO_DOCK` | warship to dock | at the warship |
| `ROUTE_ESCAPE` | warship to dock | the red button was pressed and the hero enters the escape cuboid; no question asked |
| `ROUTE_DOCK_TO_SCIENTIST` | dock to scientist | both missions are done, the warship's and the scientist's: the hero has to find Fred by another way first |
| `ROUTE_SCIENTIST_TO_DOCK` | scientist to dock | at the scientist |

The hero presses Triangle while the help text shows. A flight takes 20 seconds. In flight the shuttle has a scale of its own, smaller at the warship; at every stop it has its full size. From 0.8 of a flight on it turns by 180 degrees. The ship follows one path and the camera two others, one for its place and one for where it looks. The w of the points on the first camera path marks events: 0 to 7 set off an explosion at that cuboid, 10 breaks the warship apart.

Two bugs of the game are in the flight (seen in game code). The place between two points of the ship's path is worked out with the point number of the camera path, which is right only while both have as many points. And if a frame skipped a mark, the explosion would take the cuboid number from the field before the list, the group of the pieces. Neither shows in the retail level: the paths of a ride have as many points as each other, and the ride is too slow to skip one (measured).

The shuttle also moves by itself, so that the hero never waits at an empty stop: three cuboids call it to the dock, the warship or the scientist.

States (`SHUTTLE_*`): SETUP, WAITS, ARMED (set by the red button, for the escape), FLIES, ARRIVED, TOO_LATE, INFOBOT_WAITS, BEFORE_MOVIE (the scene in which they take it), AFTER_MOVIE (from the start of the movie), AFTER_SCENE (from the start of the scene after it). TOO_LATE has no code of its own: the shuttle stays where it is. The infobot is hidden until the escape has arrived. In INFOBOT_WAITS the hero has to come within 3.5 units of the infobot.

| Offset | Field |
|---|---|
| 0x020 | the hero's ride on it (MobyRide) |
| 0x060, 0x074, 0x088 | paths of the camera, its aim and the ship, one for each route |
| 0x09C | route on offer, -1 none |
| 0x0A0 | cuboids of the three stops |
| 0x0AC | cuboid where the hero stands during a flight |
| 0x0B0, 0x0B4 | turn at the end of a flight, 0 to 180 degrees, and its velocity |
| 0x0BC, 0x0C0 | the stop it is at, the route it flies |
| 0x0C4, 0x0C8 | scale at the start and end of the flight |
| 0x0CC | group of the warship pieces |
| 0x0D0 | cuboids of the eight explosions |
| 0x0F0 | cuboid that starts the escape |
| 0x0F4 | how far the flight is, 0 to 1 |
| 0x0F8, 0x0FC | missions of the warship and the scientist |
| 0x100 | the three cuboids that call it |
| 0x10C | the infobot |
| 0x110, 0x114 | start the ride (WAITS does it, after ARMED in the next update); this is the escape |

## Warship pieces (classes 1091 to 1098 and 1103, 21 placed)

`warship_piece_update`, `struct WarshipPieceVars`. The ship seen from outside is made of parts: hull, engines, wings (measured). They bob together on a sine of 600 frames, but not while the hero is held still by a scene. At mark 10 of the escape each one gets a velocity away from the middle, smaller ones a higher one, and a spin. They slow down as they drift and are deleted when the scene ends.

Vars: velocity (its w is the height it bobs around, later the speed) and spin.

## Red button (class 1118, 1 placed)

`red_button_update`, `struct RedButtonVars`. States (`RED_BUTTON_*`): SETUP, COVERED, OPENS, WAITS (for a press), PRESSED, OUTSIDE_VIEW, HOLDS, DONE. The countdown moby starts OPENS. The two lids are mobys of class 1145. The press needs the hero within 3.7 units.

In OUTSIDE_VIEW the camera stands outside and rises. A sweep turns through about 107 degrees, and each of nine cuboids explodes as the sweep passes its direction. Nothing turns on screen: the direction of a cuboid is only the time when it explodes. Then the hero is put in front of the button, the camera shakes, and the shuttle is armed (state 2, `SHUTTLE_ARMED`).

| Offset | Field |
|---|---|
| 0x00, 0x04 | cuboids of the outside camera and of the hero |
| 0x08 | cuboids of the nine explosions |
| 0x2C, 0x30 | time of the scene and its velocity |
| 0x34 | shuttle |
| 0x38, 0x3C | the two lids |
| 0x40 | timer |
| 0x44, 0x48 | set but not read in this file |

## Escape countdown (class 1108, 1 placed, no model)

`countdown_sequence_update`, `struct CountdownVars`. It runs the whole escape.

| State (`COUNTDOWN_*`) | What happens |
|---|---|
| SETUP | Deletes itself if the mission is done. Turns off the gas vents and hides two groups of snappers. |
| WAITS_FOR_BUTTON | Waits until the guards are dead, then starts the button. Speaks the first line when it is pressed. |
| BUTTON_SCENE | After the button's scene: hides the commandos, wakes frogs and snappers, turns on the vents, opens the split door, changes the music, starts the camera flight. |
| SHOWS_THE_WAY | The camera flies the way back, one point of the path a frame, and looks at the point 29 before it, so it flies backwards. Spark emitters start as they come into view. |
| COUNTS | Counts down 45 seconds and draws the timer. The camera shakes every 8 to 10 seconds. A line is spoken with 15 seconds left. |
| TOO_LATE | Too late: the shuttle stays (`SHUTTLE_TOO_LATE`), the picture fades, then `count_hero_death` makes the main loop load the level again. All mobys are new, so the shuttle, the button and the countdown start over. |
| ESCAPED | The hero got away. |

The voice (`queue_moby_dialogue_line`) has one line for the start, three for the end of the camera flight, of which it takes one that it has not used yet, and one for the last 15 seconds. There are six columns for languages, and the first five are used: English, French, German, Spanish, Italian.

| Offset | Field |
|---|---|
| 0x00 | gas vents |
| 0x04, 0x08 | snappers that come with the escape |
| 0x0C | cuboid 16, which is raised by 10. It is the trigger of the two frog spawners 642 and 643 (their var 0x04) and lies too low until the escape, so that the frogs come only then (measured) |
| 0x10 | commandos that go |
| 0x14, 0x18 | frogs that come |
| 0x1C | guards of the button |
| 0x20 | split door |
| 0x24, 0x28 | path of the camera, cuboid of the hero meanwhile |
| 0x2C, 0x30, 0x34 | red button, shuttle, spark emitters |
| 0x38, 0x50, 0x68 | lines: start, the last 15 seconds, three at random |
| 0xB0 to 0xC0 | path index, timer, fade, fade delay, shake timer |

## Fred (class 1105, 1 placed)

`fred_update`, `struct FredVars`. The game calls him "Scrawny Scientist" on screen (documented: docs/game/datamining.md). Four frogs attack him. He stands back until they are dead and the hero talks to him.

His talk has three steps (measured): he introduces himself, he names the price of the Grindboots when the hero has too few bolts, and he sells them. The mission is done after the first step, because it is only to find him, and the door to the shuttle opens so that the hero can go for more bolts. The sale takes the bolts, closes that door, saves the game and shows a help text, while the camera points out the other door, to the grind rail. Fred is hidden from then on. When the hero grinds, the door to the shuttle opens again and Fred is deleted. The rail leads back to the dock (measured). He does not come back once the hero has the Grindboots.

The doors are iris doors (class 1021). A door that got a call to open or to close no longer opens when the hero comes near: it stays as it is until the next call (seen in game code). Fred's code also opens the door to the rail for a hero who grinds before the sale; without the boots that does not happen in play: Fred is gone once the hero has them.

His head and body turn to the hero, the head for the larger part. With nobody near he looks at a random place every 3 to 5 seconds.

States (`FRED_*`): SETUP, WAITS, TALKS, SHOWS_THE_WAY (ends with a fade to black), PICTURE_RETURNS, HIDDEN.

| Offset | Field |
|---|---|
| 0x000 | dialogue (DialogState); the name on screen at 0x020 |
| 0x040, 0x0C0 | turn of the head and the body (JointTurn) |
| 0x140 | place he looks at when idle |
| 0x158, 0x15C | timers: looks at the hero, next idle look |
| 0x160, 0x164 | the door to the grind rail, the door to the shuttle |
| 0x168 | cuboid in which he starts to talk from 16 units instead of 3.7 |
| 0x16C | -1, not read |
| 0x170 | the frogs |
| 0x174, 0x176 | delay before he talks; stands back |
| 0x178, 0x17C | camera blend and its velocity |

## Containment tube (class 1083, 2 placed)

`containment_tube_update`, `struct ContainmentTubeVars`. A glass tube with an alien snapper in it. It breaks once the energy sphere of the linked holder (class 1038) is shot. If the hero is within 32 units they get to see it: fade, a camera on the tube, then the camera moves behind them. The glass breaks when the snapper moves. Farther away it breaks at once. An empty tube would not wait for the sphere, but both tubes of the level have a snapper (measured).

The tube then becomes class 1084, and 50 shards fly. In the US and PAL v1.00 versions the shards always fly; the later versions leave them out when the tube is empty.

The moby is only the metal rings (measured). The glass is drawn by a callback: 96 quads whole, 64 broken, and each in two variants.

| Offset | Field |
|---|---|
| 0x00 | which variant of the glass |
| 0x04 | 1 while whole |
| 0x08 | energy sphere holder, -1 none |
| 0x0C | cuboid that is moved to the hero, then -1; the snapper wakes when the hero is in it |
| 0x10, 0x14 | cuboids of the hero and the camera during the shot |
| 0x18, 0x1C | camera blend and its velocity |
| 0x20 | the snapper |
| 0x24 | timer |

States (`TUBE_*`): SETUP, WAITS, FADES, IS_WATCHED, BROKE_FAR_AWAY, DONE.

## Electric fence (class 1123, 4 placed)

`electric_fence_update`, `struct ElectricFenceVars`. Two posts with arcs between them: four arcs of 30 points, drawn again at each of four heights. It hurts whoever touches it, along two lines. It goes off once the energy sphere of its holder is shot: the arcs burst into particles. A fence can name another one that has to be off first; until then it is inert.

States (`FENCE_*`): SETUP, WAITS (for the other fence), ON, BURSTS, OFF. Vars: points 0x000, their velocities 0x780, a timer for each arc 0xF00, the other fence 0xF10, the holder 0xF14, the sound 0xF18.

## Frog spawner (class 1066, 6 placed)

`frog_spawner_update`, `struct FrogSpawnerVars`. A square pipe, open on top. It opens when the hero enters its cuboid and lets one waiting frog out every 20 frames (at 60 a second) until its group is empty. Every group in the retail level holds frogs only (measured).

Vars: group 0x0, cuboid 0x4, timer 0x8.

## Spark emitter (class 1512, 26 placed, no model)

`spark_emitter_update`, `struct SparkEmitterVars`. It either throws a spark, now and then 5 to 9, about twice a second (SPRAYS), or single sparks all the time and five at once every 1 to 2 seconds (BURSTS). Some wait for the countdown, which starts those that come into view during its camera flight; they begin with a small explosion. Those that never come into view never start.

Vars: bursts 0x00, waits to be started 0x04, timers for the spray 0x20, the burst 0x24 and the start 0x28.

## Help hints (class 1348, 1 placed, no model)

`Level6_UpdateHelpHints`, `struct HelpHintVars`. It watches six Gadgebots, a group of frogs, two cuboids, one commando and the Trespasser pad. It shows help texts for them. The one about the bot device comes only on a later visit, 8 to 18 seconds (7 to 22 at 50 Hz) or more after the last, because the time of the last one is rounded down to 10 seconds. Of the two about the Taunter, to use it or to buy it, only one ever comes.

## Sparks on the infobot (class 1551, 1 placed, no model)

`infobot_sparks_update_l06` makes sparks on a joint of the infobot in the first two seconds of scene 5. That scene follows the movie of the infobot, and only when the hero has the Hoverboard; the scene in which he takes the infobot is 12.

## Hangar door (class 55, 2 placed)

`hangar_door_update`, `struct HangarDoorVars`. Two leaves of the door that the hero's ship flies through. Each turns around the same cuboid by up to 20 degrees, one to each side. They stand open when the ship comes to land and shut behind it, and they open when it flies away to another level (seen in game code). When the hero only gets in they do not move. Both are the same model, and one stands on its head.

Vars: cuboid 0x00, yaw when shut 0x04, velocity 0x08, distance to the cuboid 0x0C, set for this scene of the ship 0x10 (cleared when the game leaves `GAME_MODE_SPACE`), goal 0x14, angle 0x18.

## Toxic gas vent (class 911, 14 placed)

`toxic_gas_vent_update`, `struct GasVentVars`. The gas hurts the hero only when they do not wear the O2 Mask. A snapper in it is hurt in any case. A vent does one of two things: it swings and blows all the time, or it stands still, blows and pauses. The escape countdown turns a group of them off when it is set up and on when the escape starts. Turning off does not stop a sound that plays, but they have not blown by then (assumed).

The hits follow the gas. For a swinging vent they are four lines, bent like the cloud, because the gas farther out left earlier. For the other kind the line grows while it starts to blow.

States (`GAS_VENT_*`): SETUP, SWINGS, BLOWS, PAUSES, OFF.

| Offset | Field |
|---|---|
| 0x20 | target info; 0x50 and 0x54 are set while the hero is in the cuboid at 0x90; no code reads them |
| 0x60 | swings |
| 0x64, 0x68, 0x6C | angle to each side, seconds for once there and back, start phase |
| 0x70, 0x74, 0x78 | seconds it blows, seconds it pauses, extra delay at the start |
| 0x7C, 0x80, 0x84 | phase, its speed, yaw in the middle |
| 0x88 | timer |
| 0x94 | sound |

Two bugs of the game (seen in game code): the first pause takes the seconds as frames, so it is too short; and one of the random times of the gas uses the wrong limit, which has no effect with the numbers of the level.

## Iris doors (class 1021)

`iris_door_update` is in gadgebot_containers_and_frog.c. This file has the three calls: `iris_door_open`, `iris_door_close`, and `iris_door_shut_at_once` for a moment when the picture is black. Each of them sets `Moby.command` to `IRIS_DOOR_OBEYS` (1), which stops the door from opening by itself. A door has seven blades of the same class (0x24) and is itself the eighth. It turns by 60 degrees.

## Force field (class 1035, 5 placed)

`beam_barrier_update`, `struct ForceFieldVars`. A ring with a field in it. It hurts and pushes back who touches it. Its damage is 5, which kills a snapper; the hero loses 1, as from every hit. It goes out when the sphere of each energy sphere holder that it is linked to is destroyed, and a linked bot door lock (class 1302) has its bot. Then the field bursts into sparks and the ring is deleted.

After three touches the player gets a help text. A field that they switched off by shooting spheres ends that; one that a bot switched off does not.

The field is drawn as four strands of 30 points at nine places of the ring. All fields share the strands, so near two of them they move twice as fast (seen in game code). `blarg_draw_strand_strip`, in `vu0_quad_transform.c`, draws four strands at once, also for the electric fences: a band 0.1 wide with a texture that runs along it, in one colour for each strand that goes by its timer. It is written by hand for the VU0, like the short function in `vector_zero.c` that sets a point to 0, 0, 0, 1.

States (`FORCE_FIELD_*`): SETUP, ON, BURSTS, GONE. Vars: four sources 0x00 (-1 none), sound 0x10, touches 0x14, time until the next one counts 0x16, brightness 0x18.

## Extending bridge (class 1028, 1 placed)

`drawbridge_update`, `struct DrawbridgeVars`. It extends when Clank finds the Hydrodisplacer outside; that is a mission, and the game is saved there. The picture is black at once and comes back with the camera on the bridge, which it shows from three cuboids. At the end it fades out and in again to Clank. On a later visit it is out from the start.

It moves in three stages that overlap: 20 pairs of plates (class 1029) slide out, then plates and posts (class 1030) fold by 90 degrees one after the other, then the posts turn by another 90. A bug of the game: the last sound of the posts on one side goes by the angle of the other side.

States (`DRAWBRIDGE_*`): SETUP, WAITS, STATE_2, FADES_OUT, EXTENDS, FADES_BACK, DONE. Vars: camera cuboids 0x60, fade 0x6C, plates 0x70 and 0xC0, posts 0x110 and 0x138.

## Split door (class 1054, 9 placed)

`split_door_update`, `struct SplitDoorVars`. Two halves, one above the other (the lower one is class 1055), slide apart when the hero is in its cuboid, and it opens the other doors of its group too. Without a cuboid it is open from the start, or locked with mode 2 until `split_door_open`, which the escape countdown calls for one door, or until a door of its group opens. With a cuboid mode 2 does nothing.

Mode 1 is jammed. It opens a little, rests, and jerks farther in turns while the halves tilt, until it stands 1.5 units open. It does not open its group. No door of the retail level is jammed, one is locked, two are open from the start, and there are two groups of two (measured).

States (`SPLIT_DOOR_*`): SETUP, WAITS, LOCKED, OPENS, JAMMED, DONE. In JAMMED `Moby.command` is the phase.

Vars: cuboid 0x00, mode 0x04, velocities 0x08, 0x0C, 0x44 and 0x48, shut place 0x10, rotation 0x20, axis 0x30, lower half 0x40, timer 0x4C.

## Lift (class 1061, 1 placed)

`CallableLiftUpdate`, `struct LiftVars`. The way outside, where nobody can breathe. Between the station and the lift is a small room that works as a lock, with an iris door at each end. One cuboid covers it (measured), and there the player is asked, on the way out and on the way in; Triangle is yes:

| Who | Question | What happens |
|---|---|---|
| Ratchet without the O2 Mask | send Clank outside | the player becomes Clank |
| Ratchet with it, inside | explore outside | they go themselves and wear the mask |
| Ratchet with it, outside | return to the docking bay | they come back in |
| Clank | return to Ratchet | the player is Ratchet again; with the Hydrodisplacer scene 3 plays once |

Each time the picture goes black, they are put to the other door of the room, and that one opens while the other shuts. The lift itself asks nothing: it goes down or up when they step on it, and comes by itself when they are at the other end within 24 units. It goes only once more after they stepped off.

States (`LIFT_*`): SETUP, NEW, AFTER_SCENE, AT_TOP, AT_BOTTOM, GOES_DOWN, GOES_UP, ARRIVED_AT_TOP, ARRIVED_AT_BOTTOM.

| Offset | Field |
|---|---|
| 0x20 | the hero's ride on it (MobyRide) |
| 0x60, 0x64, 0x68 | iris doors: from the station to the room, from the room to the upper end, at the lower end |
| 0x6C | the moby that the player becomes as Clank |
| 0x70 | cuboid of the question |
| 0x78 | cuboid with both heights: its middle and its upper face |
| 0x7C, 0x80 | cuboids of the hero inside and outside |
| 0x84, 0x94 | they are outside; Ratchet puts their mask on (`wears_mask`, set for Clank too when the lift comes down to them) |
| 0x8C, 0x90 | velocity, timer |
| 0x9C | glow |

## Breakable props (classes 1660 and 1664, 6 and 20 placed)

They break at one hit, give bolts, throw two shards and leave a broken copy. 1660 is a round orange dome, 1664 one large and two small blue domes (measured). They look like lamps (assumed).

## The two-layer meshes

`draw_dual_texture_50_quad_mesh`, `_58_` and `_864_` are draw callbacks of class 1062 in hangar_door_and_gas_vents.c. Each draws a mesh twice; the first texture slides with the turn of the camera, like a reflection, and the second one is see-through. So they are glass. `dual_texture_mesh_update` registers them.

| Quads | Where (measured) | Drawn |
|---|---|---|
| 50 | a half circle of windows by the dock | with the camera in certain cuboids |
| 58 | a round bay near the dock and one window in the room of the red button | always |
| 864 | the tube around the grind rail from Fred to the dock | with the camera in certain cuboids, or while the hero grinds |

## Progress flags

Rows of `gSpecialItems` that this level sets (seen in game code). The mission list looks at some of them.

| Row | Set when |
|---|---|
| 32 | the hero reaches the lift |
| 33 | the hero is at the warship |
| 34 | the red button can be pressed |
| 35 | the Alien Queen is dead |
| 36 | the infobot is at the dock |
| 37 | the Trespasser pad was used |

## Where the facts come from

- Code: src/overlays/l06_blarg/fred_and_commando.c and hangar_door_and_gas_vents.c, and their version copies; helpers in space_commando_and_door_lock.c and gadgebot_containers_and_frog.c.
- Which class runs which function: the moby table of level 6.
- Counts, groups, cuboids and links: the PAL level data, read with tools/extract.
- Looks: the class models, rendered from the same data.
- (tested): seen in the [running game](testing_in_game.md).

## Unknown

Set, but read by no code that was found: the command that the last warship piece gets, vars 0x44 and 0x48 of the red
button, 0x150 and 0x16C of Fred, 0x74 and 0x88 of the lift, and the two values that a gas vent sets in its target info.
