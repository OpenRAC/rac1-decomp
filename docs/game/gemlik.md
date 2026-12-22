# Gemlik Base's objects

Level 13. The files are in `src/overlays/l13_gemlik/`:

| File | What is in it |
|---|---|
| `scene_controller.c` | the story, and small mobys around it |
| `turrets_and_fighter_jet.c` | lifts, turrets, Robosquawkers, the hero's jet |
| `qwark_starfighter_and_forcefield.c` | the boss, force fields, commandos, water, the turning lift |
| `space_fighters_and_rockets.c` | what flies in the fight, turning doors, towers, switches |
| `moby_group_switches.c` | stops the mobys of the base while the hero flies |
| `variants.c`, `joint_particle.c`, `voice_position.c` | the sky, a particle, the hum of the towers |

The fight with Qwark has its own page: [gemlik_starfighter.md](gemlik_starfighter.md). Pvars that more than one file
uses are in `include/pvars/gemlik.h`, the others are in the C files.

Where facts come from: **(code)** read from the C, and so is all without a tag; **(data)** read from the placed mobys,
cuboids and paths of PAL v2.00; **(assumed)** a guess that fits. Nothing was tested in a running game.

Times are in [ticks](README.md#words). Lengths are in metres, the unit of the game's
positions. A mission is done when its byte in `saved_mission_state` is `MISSION_DONE`. The numbers of mobys, cuboids and
paths below are those of the level's own lists (data).

## The way through the level

One moby, 936, goes through the story (`gemlik_scene_controller_update`, states `GEMLIK_*`). What was seen is kept in
`gSpecialItems`, entries 100 to 102.

1. On the first visit scene 0 plays.
2. The hero crosses the base. What is in the way, and what opens it:
   - five force fields: each has a tower that must be shot down (see [Force fields](#force-fields-and-their-towers));
   - two force fields: four switches must all be hit;
   - the door in front of the last lift: the enemies of the groups 44, 26 and 20 must be beaten;
   - two doors at the roofs: they open when the hero comes near, into the cuboids 11 and 12.
3. In cuboid 6 the hero meets Qwark: scene 1 plays, and then the hero is in the jet at once.
4. The fight. When the starfighter is gone, scene 2, movie 14 and scene 3 play. Oltanis is unlocked, the purple ship
   (moby 801) is shown and becomes the hero's ship, and the game is saved when the jet is gone.

If the scene of the meeting was seen but the fight was not won, the jet (moby 116) stands ready: the hero gets in with
Triangle.

## Classes

| Class | Object | Update | Placed |
|---|---|---|---|
| 6 | volume trigger | `moby_volume_trigger_update` | 4 |
| 21, 244 | lift | `gemlik_lift_update` | 1, 3 |
| 29 | Blarg turret | `blarg_turret_update` | 9 |
| 36 | its gunner | `blarg_gunner_update` | made by code |
| 63 | Robosquawker | `robosquawker_update` | 85 |
| 69 | the hero's jet | `JetFighterUpdateL13` | 1 |
| 82, 83 | rocket and mine of the starfighter | `level_13_homing_rocket_update`, `update_level_13_mine_83_projectile` | made by code |
| 101 | hovering Blarg fighter | `hover_fighter_update` | 6 |
| 111 | escort of the starfighter | `blarg_space_fighter_update` | 8 |
| 127, 128, 159, 169 | half of a turning door | `turning_door_update` | 8, 8, 4, 4 |
| 170 | tower of a force field | `forcefield_tower_update` | 5 |
| 212, 1412 | asteroid, its pieces | `asteroid_update` | 130, made by code |
| 224, 228 | pickups for the jet: rockets, health | `ShipPickupUpdate` (shared) | 8, 8 |
| 231 | switch that must be hit | `linked_switch_group_update` | 4 |
| 295 | rocket of the jet | `fighter_jet_rocket_update` | made by code |
| 352 | shield of the starfighter | `qwarks_starfighter_shield_update` | made by code |
| 388 | Qwark's starfighter | `qwarks_starfighter_update` | 1 |
| 389 to 396, 399, 400, 401 | its parts and its weak spot | `qwarks_starfighter_part_update` | made by code |
| 404, 405 | force field | `forcefield_update` | 2, 3 |
| 533 | purple ship | `purple_ship_update` | 1 |
| 558 | help about the towers | `tower_help_update` | 1 |
| 667 | state relay | `moby_state_relay_update` | 1 |
| 674, 677, 680 | force field that watches another moby | `controller_linked_gate_update` | 1, 1, 2 |
| 1233 | rocket of the hovering fighter | `attached_rocket_update` | made by code |
| 1238 | shot | `gemlik_projectile_update` | made by code |
| 1261, 1634 | poison vessel, its fragments | `poison_vessel_1261_update`, `poison_vessel_fragment_update` | 55, made by code |
| 1262 | Blarg space commando | `BlargSpaceCommandoUpdate` | 16 |
| 1263, 1393 | tile of water | `gemlik_bobbing_pool_tile_update` | 17, 5 |
| 1270 | lift that turns | `Lift1270Update` | 1 |
| 1271 | waits until groups are beaten | `GroupClearedSetState` | 1 |
| 1353 | the story | `gemlik_scene_controller_update` | 1 |
| 1403 | marker of the starfighter | `starfighter_marker_update` | 1 |
| 1558 | sparks of the infobot | `SparksTriggerL13_Update` | 1 |
| 1577 | watcher of a small group | `tracked_group_watcher_update` | 4 |
| 1632 | hit proxy | `hit_proxy_update` | made by code |
| 1805 | Blarg ship on the ground | `blarg_ship_1805_update` | 8 |

## Lifts

Four lifts go straight up (mobys 8, 390, 391, 392) and one turns over by 180 degrees on its way (moby 934,
259.8 to 310 m, data). All work alike:

- The hero stands on it: a camera beside the hero takes over in about a second, then it goes to its other end. It waits
  there until the hero has got off.
- The hero is on the floor of the other end, 5 to 32 m away: it comes by itself.

The heights of the four are 328.5 to 402.2, 290 to 302, 284 to 306.1 and 248.2 to 307.2 m (data). They speed up to 40
m/s at most. `Moby.command` holds the direction while the camera moves (`LiftState`), then `LIFT_WITH_HERO` or
`LIFT_WITHOUT_HERO`.

## Doors that turn

Two halves turn open and shut. Each half watches another moby: it opens when that has the state `turn_state`, and shuts
in `return_state`. When its mission is done, a half watches nothing any more and stays open. What they watch (data):

| Halves | Watch | Open when |
|---|---|---|
| 127, 128, five doors | the lifts 934, 390, 391 and 392 | the lift has come to that end |
| 127, 128, one door | moby 935 | the groups of enemies are beaten |
| 127, 128, one door | nothing | at once |
| 159, 169, two doors | the volume triggers 3 and 4 | the hero comes into their cuboids |
| 159, 169, two doors | the jet, 116 | it stands; they shut when the flight begins |

BUG: a half that is open tests whether it has an end sound but plays its start sound, and when it shuts it is the other
way round.

## Switches

Four switches in group 1, with 2 health each (data). One that is hit turns green. There is no time limit (data), though
the code has one: then all would be shut again. When the last one is hit, all go to `HIT_SWITCH_IS_OPEN` for 3600 ticks
(data). Two force fields (674, 677) look at that state and are off as long.

## State relay (667)

Moby 826 passes on what another moby does. In turn it waits until the moby that it watches has one of the states "a",
then one of the states "b", and each time sets the state and command of a third one. It watches moby 935, which waits
for the groups of enemies, and gives command 1 to moby 831 (class 737) when they are beaten (data).

## Force fields and their towers

**With a tower** (404, 405). Each of the five has a tower (mobys 229 to 233, data). A field does 1 damage to what
touches it. When its tower is shot down, it fades out.

A tower has 2 health (data). Only hits from higher than its top count, so not those from the ground beside it: the
Devastator and the Visibomb do it. A hit proxy makes it easier to hit. When it falls, it explodes three times and
breaks, and it stays destroyed.

Moby 802 tells the hero about this in cuboid 7, as long as tower 230 stands, or the hero has neither of the two weapons.
The same moby makes the hero wear the O2 Mask everywhere outside of cuboid 66.

**That watch another moby** (674, 677, 680). These only block the way. They fade in and out in 20 ticks, and the hero
can pass from the moment that one starts to fade out. The first two are off while the switches are open. The two of
class 680 are on while the hero flies the jet (data).

## Blarg turrets (29) and gunners (36)

A turret stands with a gunner on it. It turns at most 68 to 70 degrees from where it was placed (data).

- It fires at a target within 20 m and stops when that is more than 22 m away: a shot in every second frame, 40 m/s.
- The first shots only reach 8 m. The range grows by 6 m each second, up to 20.
- The turret itself cannot be hurt. Its gunner has 1 health, and is shielded within 95 degrees of the front. When the
  gunner dies, the turret explodes.

## Robosquawkers (63)

Birds of metal, in twelve groups. `RobosquawkerVars.kind` says how one starts:

| Kind | |
|---|---|
| `SQUAWKER_KIND_FLIES` | hovers 6 m up; goes to random places within 4 m of its home, or along a path |
| `SQUAWKER_KIND_WALKS` | stands on the ground |
| `SQUAWKER_KIND_IN_CROWD` | the same. When frames take too long, some of the crowd go away, while its group has three or more |

It sees a target within 16 m (12 to 55 in some groups, data), and twice as far for 240 ticks after a Taunter. When one
sees the hero, it tells its whole group (`SQUAWKER_ATTACK`).

| State | Name | |
|---|---|---|
| 1 | `SQUAWKER_STANDS` | |
| 2 | `SQUAWKER_IS_STARTLED` | turns its back to the target until that is near enough |
| 3 | `SQUAWKER_CHASES` | 4 m/s, 30 degrees to one side of the way; changes the side every 30 to 90 ticks |
| 4 | `SQUAWKER_PECKS` | within 1.5 m (2.3 when the target is a chicken), 1 damage in frame 13 |
| 5, 12 | `SQUAWKER_GOES_HOME`, `SQUAWKER_IS_STUCK` | |
| 6, 7 | `SQUAWKER_IS_THROWN`, `SQUAWKER_IS_CARRIED` | by a hit; by the Suck Cannon |
| 11 | `SQUAWKER_JUMPS` | |
| 14, 15, 18 | `SQUAWKER_HOVERS`, `SQUAWKER_FLIES`, `SQUAWKER_FLIES_PATH` | no target |
| 16, 17 | `SQUAWKER_TAKES_OFF`, `SQUAWKER_DROPS` | up again; down to attack |
| 99 | `SQUAWKER_DIES` | it has 1 health (data) |

Nothing sets the states 8, 10 and 13.

## Blarg space commandos (1262)

Sixteen, with 2 health. A commando stands and turns to its target. It walks at 4 m/s.

- Less than 15 m away: a shock wave over the ground, an arc of 45 degrees at 6 m/s that lasts for 150 ticks. After it
  there is a pause of 90 ticks. Each point of the arc keeps 0.35 m above the ground and fades where it runs into
  something. Two neighbours that are still whole hurt what is between them.
- Within 4 m: a strike with the claw.
- A Taunter lures it out for 180 to 240 ticks. It comes as near as the border of its area lets it, and strikes whatever
  is there.

## Hovering Blarg fighters (101)

Six. One waits until a target is near and in its area. If it has a place of its own to attack from, it first goes there.
BUG: only up or down, as its x and y are put back to its home each frame. Then it fires a rocket each second.
The rocket hangs at a joint of the fighter until it is launched, flies straight, and does 1 damage. A drone of
the Drone Device stops it.

## Poison vessels (1261)

One hit breaks a vessel. Its blast grows for 20 ticks from 0.5 to 4.5 m and does 4 damage to all mobys, also to other
vessels (data).

## Water

22 tiles rise and fall all the time, but not while the hero dies. The moby of tile 0 sets up all of them, moves the
waves on and has them drawn. While the hero flies the jet the water stands still and is not drawn.

## Small ones

- **Volume triggers** (6): each time that the hero comes into its cuboid, one sets its own state and command. Two doors
  watch the state of the mobys 3 and 4. Nothing was found that reads those of the mobys 2 and 5.
- **Group watchers** (1577): one deletes itself when fewer than 3 (data) of its mobys are left.
- **Blarg ships** (1805): eight stand in the base and can be destroyed. They stay destroyed. The last one gives a skill
  point.
- **Marker** (1403): is always where the starfighter is, and goes along path 47 (data) when that falls. Probably for a
  camera (assumed).
- **Purple ship** (533): it hides itself unless it is the ship that the hero came with.
