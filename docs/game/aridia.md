# Aridia's objects

The objects of level 2 and how they work together. The code:

- `src/overlays/l02_aridia/sand_shark.c`: the sand sharks and their nests, the Constructorbots, the elevators, the
  transport pod, the machines in the background, the doors and the rocks.
- `src/overlays/l02_aridia/background_ship_and_skid.c`: Skid McMarx with the hunt for the sand sharks, his agent, the lift
  car, the sea, the rocket, the Helpdesk hints, the smoke vents and `pose_camera_change_mode`.
- `src/overlays/l02_aridia/hud_frame_and_sky_shells.c`: the two counters of the hunt on the HUD, and the sky.
- `src/overlays/l02_aridia/class_1b1_moby_flag.c`: how the Sonic Summoner is drawn in the scenes.
- `include/pvars/aridia.h`: the vars of Skid, which the sharks change too, and the rows of `help_records`.

What other levels have too is in `src/overlays/shared/`, mostly in `trespasser_pad_and_background_ships.c`.

Tags: (seen in game code) is what the matched C does, and so is all without a tag. (measured) was read from the placed
objects and their vars in the PAL 2.00 files. (assumed) has no proof. Nothing was watched in the running game.

Times are in [ticks](README.md#words). A mission is done when its byte in `saved_mission_state` is
255. Numbers of cuboids and paths are places in the level's own tables.

| Class | Object | Update | Placed |
|---|---|---|---|
| 580 | sand shark | `sand_shark_update` | 115 |
| 668 | sand shark nest | `sand_shark_nest_update` | 7 |
| 755 | sand shark egg | `sandshark_egg_update` | none, and nothing found makes one |
| 612 | Constructorbot | `constructorbot_update` | 15 |
| 788 | Skid McMarx | `SkidMcMarxAridiaUpdate` | 1 |
| 786 | Skid's agent | `skids_agent_update` | 1 |
| 651 | elevator | `ElevatorUpdate` | 3 |
| 713 | transport pod | `transport_pod_update` | 1 |
| 792, 789 | lift car and its pole | `lift_car_update` | 1 |
| 735, 736 | doors of the rocket | `rocket_door1_update` | 1 of each |
| 615 | Trespasser pad | `trespasser_pad_update` (shared) | 1 |
| 743, 744 | halves of the Trespasser door | `trespasser_door1_update`, `..._door2_update` | 1 of each |
| 1005 | the Trespasser that lies there | `gadget_pickup_update` (shared) | 1 |
| 762 | rocks that block a way | `rocks_update` | 1 |
| 707, 734 | platform that turns | `RotatePlatformUpdate` | 3 and 1 |
| 758, 803 | targets for the Swingshot | `swingshot_versatarget_update` (shared) | 11 and 6 |
| 1324 | hints and a skill point | `help_hints_update_l02` | 1 |
| 733, 1208 | rocket launcher and its rocket | `rocket_launcher_update`, `launcher_rocket_update` | 1, made by code |
| 1212, 1213 | background ships | `background_ship_1_update`, `background_ship_2_update` (shared) | 6 and 6 |
| 656, 675, 732 | bulldozer, grab crane, crane | `bulldozer_update`, `grab_crane_update`, `crane_update` | 2, 1, 3 |
| 1479 | smoke vent | `smoke_vent_update` | 5 |
| 854 | sea | `ocean_aridia_update` | 1 |

## Missions and the order of things

The numbers are those that the objects carry (measured). They are not the order of the mission list, which has
other rows: Locate Skid McMarx, Help Skid get to his ship, Find Skid's agent, Bring prize to agent, Use your Swingshot.
Mission 1 has Constructorbots and sharks, 4 only sharks.

- **Mission 0, Skid's agent.** The first talk with the agent does it. That also starts the transport pod.
- **Mission 2, the hunt for Skid.** Kill all sharks and nests round the rocket. Skid comes out and gives the Hoverboard.
  That also starts the lift car.
- **Mission 3, the Trespasser.** It lies high up, where the Swingshot targets lead (measured). With it the lock of its
  pad can be opened.

The Zoomerator comes later: the hero wins it with the Hoverboard on Rilgar, brings it back, and the agent gives the
Sonic Summoner for it.

## The hunt for Skid

`update_skid_mcmarx_relocation_sequence`; `SkidVars.hunt` says how far it is.

1. The hero comes into the area of the hunt (cuboid 34, measured). The HUD shows two counters: sharks and nests that are
   left. Outside the area they go away again, but nothing is lost.
2. 80 of the 115 sharks, those of missions 2 and 4, and all 7 nests count themselves in Skid's vars (measured). A shark
   takes itself off when it dies; a nest that throws it out adds one again. A dead shark is deleted once its group has
   no nest, so any order can end the hunt, but nothing is won for long while the nests stand.
3. When both numbers are 0, a second passes (measured), and the picture is black for a moment. Skid stands at his
   meeting place (cuboid 35) with the hero 1.5 in front of him. The two doors of the rocket open.
4. The talk starts by itself. After it the hero has the Hoverboard, the mission is done, the game is saved and Skid is
   gone.

## Sand shark (580)

It has 1 health, so nearly every hit kills it. It lives under the sand of its area, the outline of a path, and comes up
when a target is near. Under the sand only a trail of dust shows.

| State | What it does |
|---|---|
| `SHARK_ROAMS` | swims round its home, below |
| `SHARK_GUARDS` | stands and waits until the target is in its cuboid |
| `SHARK_CHASES`, `SHARK_BITES` | runs at the target and bites from 1.5 away |
| `SHARK_CHASES_BELOW` | the first part of a chase, under the sand; it comes up within 12 of the target and cannot bite before |
| `SHARK_RUNS_TO_EDGE`, `SHARK_WAITS_AT_EDGE` | angry, but the target is outside its area |
| `SHARK_GOES_HOME`, `SHARK_GOES_HOME_BELOW` | the target is gone |
| `SHARK_DIVES...`, `SHARK_RISES...` | on the way under the sand or out of it; the end of the name says what comes next |
| `SHARK_WAITS_IN_NEST`, `SHARK_FLIES` | hidden until the hero comes, then jumps out |
| `SHARK_IS_SUCKED` | the Suck Cannon has it |
| `SHARK_DIES`, `SHARK_WAITS_FOR_NEST`, `SHARK_IS_LAUNCHED` | see below |
| `SHARK_WAITS_FOR_MOUSE` | hidden until the Sonic Summoner has brought out the sand mouse |

A hit makes its whole group angry for 4 to 5 seconds. A dead shark stays as a hidden object while its group has a nest.

**Nest (668).** Throws dead sharks of its group out again, one after another. It has 3 health, and fire kills it at
once. It waits 15 ticks longer for each time the hero died in its mission, for at most 20 deaths. The bolts of the new
sharks are taken from the nest's own, twice for each throw. But the nest always keeps at least 1, so each later shark
can still carry 1.

## Constructorbot (612)

It works or waits until the hero comes, and then guards its post, a cuboid. It never goes after the hero: with nobody
near the post it walks round it (`BOT_WANDERS`). With somebody there it aims, burns with a flame 4 long (measured), and
rests (`BOT_AIMS`, `BOT_ATTACKS`, `BOT_RESTS`). It has 3 health. A hit of at least 1 throws it back.

## Ways through the level

**Elevator (651).** Goes from the top to the bottom of its cylinder and back when the hero stands on it. It comes by
itself when the hero is within 20 and at the height of its other end. One kind waits for a first ride; that starts by
itself once the hero has the Trespasser. On the way down it stops over the head of the hero.

**Transport pod (713).** Hidden under its hatch until its mission is done. The hero steps on it, it closes, sinks 6, and
is at the other stop at once with the hero. Only the camera flies the whole way, along a path. When the hero is within
16 of the other stop it comes there by itself.

**Lift car (792).** Hangs on joint 0 of its pole (789), whose animation moves it. `CAR_WAITS_FOR_MISSION` until its
mission is done. It goes when the hero steps on it, and comes when they are within 16 and at its other end (5 higher or
lower). On the way it stops while the hero is right below it. After a ride `command` is 1 until they step off, so it
does not start again at once.

**Rocks (762).** A hit of a weapon or a blast breaks them for good; the saved game keeps it.

**Trespasser door (743, 744).** Each half slides 2 to its side when the lock of the pad is open.

**Doors of the rocket (735, 736).** Open when Skid sets their `command` (`ROCKET_DOOR_MUST_OPEN`). After mission 2 they are
open from the start. In cutscenes they are hidden as long as `command` is 0.

## Skid's agent (786)

It waits where it stands until the hero has the Sonic Summoner, and is gone after that.

- Without the Sonic Summoner, whoever comes within 3 is told about the race on Rilgar. Not at the first visit, and only
  when 8 to 18 seconds (7 to 22 at 50 Hz) have passed since they were last there (the time is noted in units of 10).
- Step 0 of the talk does its mission and sets a checkpoint. Step 2 is the trade: the agent hides, movie 2 plays, the
  hero gets the Sonic Summoner and the game is saved.
- `AGENT_CAMERA_LEAVES` flies the camera between two cuboids and fades the picture out. Nothing found sets that state.

Skid and the agent look at a hero who moves within 8 in front of them, for two seconds, and at random places otherwise.

## Hints and the skill point (1324)

One unseen object. Each hint has its cuboid and its row in `help_records`, which counts how often it was shown and when.

| Hint | When |
|---|---|
| quick select | never used, and the hero has two things for the hand |
| buy the Pyrocitor | they do not have it and died 3 times in mission 2 |
| try the Pyrocitor | they have it and died 6 times there |
| camera stick | the camera was not turned three times yet |
| camera is reversed | both directions are reversed in the options |
| needs the Swingshot | at once, and again after 8 to 18 seconds (7 to 22 at 50 Hz) away |
| use the Swingshot | they have it; the first visit is only noted |
| swing farther | let go twice and still at the target |
| Trespasser pad | stands on one; ten seconds later how it is controlled |

A bug of the game: the hint to try the Pyrocitor should not come when that was used in the last five minutes, but the
code looks 20 rows too far in the table of uses.

The skill point is for a swing from cuboid 83 to cuboid 82 without touching the ground. The same object also sets
special item 20 when the hero comes into cuboid 44. From then on the mission "Use your Swingshot" is in the list.

## Scenery

- **Rocket launcher (733).** Waits 1 to 3 seconds, turns to a random side, fires. The rocket (1208) climbs, leaves smoke
  and is deleted a second after it was last seen. It hits nothing. The sound of the shot comes later the farther the
  camera is away, 100 units a second; within 100 there is no delay.
- **Smoke vents (1479).** Two kinds. The small one does nothing while it is out of view. The other one changes every 2 to
  3 seconds between smoke that comes out at once and smoke that comes slowly. Both also throw sparks.
- **Sea (854).** Seven pieces in three groups. A group is drawn while the camera is in its cuboid.
- **Bulldozer, cranes.** Animations with random waits.
- **Background ships (1212, 1213).** Fly along paths. Three of them shot down give a skill point.

## Changes between the versions

In the US and the first PAL version a shark that dies has no explosion
(`sand_shark_update`, `#if` in the source). All other differences are only the place of a flag in the record of the
cutscene (`CutsceneState.moves_hero`).
