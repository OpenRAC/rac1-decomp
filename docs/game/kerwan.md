# Kerwan's objects

Level 3, Metropolis. The objects are in two files, and two small ones hold one function each:

- `src/overlays/l03_kerwan/train_locomotive.c`: the train, the moving platforms, the ships in the sky, the robot dogs
  and the robots with a rocket gun.
- `src/overlays/l03_kerwan/taxi_and_mine_layer.c`: the mine layers, the taxis and the lift, the people who talk, the
  moving ramps, the hints, the lampposts and one camera.
- `src/overlays/l03_kerwan/joint_particle_helpers.c`: the sparks of scene 5.
- `src/overlays/l03_kerwan/rotate_point_about_axis.c`: a rotation that only the robots ask for, and do not use.

The helicopter, the enemies called Fred and the garage door are in
`src/overlays/shared/helicopter_gunship_and_spawners.c`: see [shared_enemies.md](shared_enemies.md). The hero's own part is in the
`hero_*` files.

Where facts come from: all without a tag is read from the C; **(data)** was read from the placed mobys of PAL v2.00;
**(assumed)** is a guess that fits. **(tested)** seen in the [running game](testing_in_game.md). Times are in [ticks](README.md#words). `Moby.command` is how mobys talk to each other. A cuboid is a box of the level that code asks "is the
hero in it?" (`is_point_in_cuboid`).

| Class | Object | Update | Placed (data) |
|---|---|---|---|
| 573 | robot dog | `robot_dog_573_update` | 87 |
| 574 | robot with a rocket gun | `rocket_robot_update` | 19 |
| 578 | mine layer | `mine_layer_update` | 5 |
| 627 | its mine | `mine_layer_mine_update` | made by code |
| 75, 115 to 120, 132 | ships | `kerwan_ship_update` | 243 |
| 795 | blimp | `kerwan_ship_update` | 3 |
| 235 | ring of a ship's trail | `parent_following_effect_update` (shared) | made by code |
| 816 | taxi to the ship | `rail_taxi_update` | 3 |
| 1012 | lift (a taxi between two places) | `rail_lift_update` | 2 |
| 822, 1210 | train engine, carriage | `metropolis_train_locomotive_update`, `train_carriage_update` | 2, 5 |
| 845 | guide of the train | `follow_smooth_path` (shared) | 1 |
| 737 | camera of a scene | `camera_scene_trigger_update` (shared) | 2 |
| 825 | sign of the Robo Shack | `robo_shack_sign_update` | 1 |
| 833 | homing rocket | `homing_rocket_update` | made by code |
| 868, 905, 928 | moving platform, small to large | `moving_platform_update` | 8, 2, 2 |
| 898, 899 | plate of a moving ramp, what sends it out | `path_mover_update`, `path_mover_spawner_update` | made by code, 4 |
| 890 | Helga | `helga_update` | 1 |
| 909 | Big Al | `big_al_update` | 1 |
| 914 | Robot Qwark | `robot_qwark_update` | 1 |
| 1342 | hints | `TutorialHintTriggerUpdate` | 1 |
| 1548 | effects of the scenes | `kerwan_cutscene_effects_update` | 1 |
| 1827 | lamppost | `lightpost_update` | 39 |

## What the hero does here

There are three ways, and the code does not fix which comes first.

- **Big Al and the course.** Big Al sells the Heli-Pack. Then the garage door to the obstacle course opens. Behind the
  course Helga sells the Swingshot.
- **The train.** The hero gets on at the station, rides on the carriages between the robots, and comes to the engine. It
  brings them to the station at the other end.
- **Back.** A taxi stands at the end of a way and takes them back to the ship.

Skill points: 3, stand on the sign of the Robo Shack; 4, shoot down a blimp; 5, break the Robot Qwark.

## The train

Five carriages hang on an engine (data). The guide, an unseen moby, flies ahead along a smooth path. The engine turns to
it and goes on by its speed, and each carriage is pulled by what is in front of it. All of them point backwards.
`TrainVars` and `CarriageVars` say what the level gives.

`Moby.command` of the engine is its state (`TrainCommand`):

| Command | What happens |
|---|---|
| 0, 1, 2 | sets up, is put on its path, and then at the station |
| 3 waits | until the hero stands in its cuboid. Music starts, and a camera shows the start for 860 ticks |
| 4 rides | round and round; full speed after five seconds. A hero who fell for a second and is 10 below the path starts again at the checkpoint |
| 5 arrives | the hero is on the engine and the start camera is off: the whole train is put on the last piece of the way, with a camera behind it, and brakes at a marked point |
| 6 has arrived | stands until the hero is back in a cuboid near Big Al, then all starts from 1 |

Robots 872 to 875 stand on carriages 14 to 17 (data). When the hero reaches the engine, the first of them that still
shows is hidden; the others stay (bug, assumed). When the train goes back to the start, the engine looks for robots in
state 16 to set them to 17, but no robot has such states (bug).

Only the first engine runs; the second has no numbers (data). `kerwan_train_in_motion` is 1 while it moves.

## Moving platforms

They go between the first and the last point of their path in 240 ticks: faster and faster for half of it, then slower
and slower. At each end they wait 60 or 120 ticks (data). A second way of moving, from point to point with a top speed
and braking, is in the code, but no platform uses it.

## Ships and blimps

All fly along smooth paths, in groups, beside and above the path by offsets so that they do not fly in one line. A group
goes on only while the camera sees one of it. A ship rolls in turns, and has an engine sound, a horn every 2200 to 3200
ticks, and puffs or a trail of rings (235), each only for some of the classes. `ShipVars` is an older form of
`PathFollowerVars`.

A hit, but not of a weak bomb, breaks a ship into three pieces (1705 to 1727; the red ships 75 and the blimps have none)
and gives bolts: 10 to 20 for the hero, 3 to 5 else. It flies on unseen for 600 ticks. Bug of the game (tested): it shows again
only when its place is out of sight in the very frame when that time ends, else never. With that time ending for all
246 ships and blimps at once, 33 stayed away.

## Robot dogs (573)

States (`RobotDogState`):

1. **Waits** at its home. It wakes when someone comes within its sight, 8 to 20 (data).
2. **Chases** them. When they are too far from its home, or 3 above or below it, it goes home.
3. **Bites** from near, slowing down on the way, for 1 health. Then it goes home, and does not bite on the way for 120
   ticks.

Some belong to a robot (574): they sit with it until it lets them go, is hit, or is dead. A dog sees twice as far while
its robot lives and has let it go, or while a Taunter calls it, and for 240 ticks after. Some come in along a path when
the hero is near, is in a cuboid, or another of their group comes in. Every hit is deadly for a dog. The Suck Cannon
cannot take it: its class has the empty functions for that.

## Robots with a rocket gun (574)

Each has 3 health. States (`RobotState`):

- **Stands**: turns to who is within its sight, then **aims** and **shoots** homing rockets (833) for as long as nothing
  else happens. A rocket goes at most 30 degrees to its side.
- **Strikes** when they are within 3.5 and no more than 3 above or below.
- **Walks** to another point of its path when they come within `flee_distance`. The next in order for almost all (data);
  else `PickNextPathNode` chooses.
- **Runs along its path** to the end when they come within `run_distance`, once.
- **Holds a dog**: lets its dogs go when it sees someone.
- **Comes in** along a path of its own, as the dogs do.
- **Turns** on the spot, and then goes back to what it did.
- **Thrown**, **falls**, **dies**: it explodes into three pieces (1744 to 1746). A robot of the train is hidden and not
  deleted. A state to bring it back is there, but nothing found sets it.

A robot goes along with what it stands on. On a carriage, so do the points of its path. One robot is a statue (876,
data): it never moves.

## Mine layer (578) and its mines (627)

It waits until someone is within 14, walks round its path, and throws five mines to its sides every 300 ticks. After a
Taunter called it, it sees up to 28 for 240 ticks. When they are more than 25 away it waits again.

A mine goes off when the hero is within 0.5 of it, when something else that can be hit is within 1, and when it is hit.
The burst reaches 2 and does 3 damage. In its first 60 ticks on the ground its own mine layer does not set it off; after
that it flies back when the mine layer comes near. After 3600 ticks it shrinks away if its mine layer is dead, else
after 5400.

## Taxis (816) and lift (1012)

Two taxis take the hero back to the ship (the third has no route, data). A taxi comes when the hero is at its stop,
takes them when they press Triangle, and flies off when they have left it.

The lift is the same machine between two places: Big Al and the vendor for one, the start and the end of the obstacle
course for the other. It comes when the hero first talks to Big Al or Helga, and then is always at the hero's end. When
the hero has bought the Swingshot, Helga's lift hides until they are at its place again.

## People

- **Big Al (909)** sells the Heli-Pack and opens the garage door (997).
- **Helga (890)** sells the Swingshot. She is gone when the hero has it.
- **Robot Qwark (914)** talks before the course until the hero has the Swingshot. A blast breaks it, for good.

## Other things

- **Moving ramps (898, 899).** Four paths covered with plates 2.9 apart, which go 3 a second.
- **Hints (1342).** For the moves and gadgets that are first needed here, each at its place. `TutorialHintVars` has the
  cuboids, `HELP_RECORD_...` are the rows of the help table (`MoveUsage`).
- **Lamppost (1827).** A hit breaks it into a piece (1829) and a stump (1828), and gives bolts.
- **Sign (825).** Turns by 27.5 degrees a second; the hero can stand on it.
- **Camera 14.** Always looks the way the level says, from behind and above the hero. In a jump it keeps its height.
