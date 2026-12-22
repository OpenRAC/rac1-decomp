# Pokitaru's objects

Level 11, an island in the sea with sewers under it. The hero brings the owner of the resort to safety, fights the
Blarg ships in a jet, and finds Fred in the sewers. The code:

- `src/overlays/l11_pokitaru/resort_owner_and_water.c`: the resort owner, the boats, Bob, Fred, the teleporters, the
  bridges, doors and gates, the water of the sewers, the crates for the jet, and the Psytcopus.
- `src/overlays/l11_pokitaru/ship_flight_and_oil_tanker.c`: the jet, the oil tankers and Blarg ships, the Puffoids,
  the boards that fold out, the energy sphere and the lamps.
- `src/overlays/l11_pokitaru/layered_render_batches.c`: the green pools and falls on the island.

`include/pvars/pokitaru.h` and `include/pvars/jet_fighter.h` have what these files share, `include/pvars/blarg_ship.h`
the Blarg ship, which the Fleet (level 17) has too.

Where facts come from: read from the C if there is no tag; **(data)** read from the placed mobys, paths and texts of
PAL v2.00; **(assumed)** a guess that fits. Nothing was tested in a running game. Distances are in metres, one unit of
the game. Times are in [ticks](README.md#words).

| Class | Object | Update | Placed |
|---|---|---|---|
| 23 | O2 Mask, hidden in the finished game | `pokitaru_pickup_update` | 1 |
| 65 | curved door | `curved_door_update` | 1 |
| 90 | Bob | `bob_update` | 1 |
| 114 | resort owner | `resort_owner_update` | 1 |
| 298 | Fred | `fred_pokitaru_update` | 1 |
| 318 | teleporter; its arms are 315 | `teleporter_318_update` | 5 |
| 361 | keeps the hero near the island | `hero_path_constraint_trigger_update` | 1 |
| 1075 | boat | `pokitaru_boat_update` | 2 |
| 1156 | bridge that builds itself; parts 1152 to 1155 | `self_building_bridge_update` | 1 |
| 1157 | fan bridge; plates 1207 | `fan_bridge_update` | 1 |
| 1158 | water tile of the sewers | `water_tile_update` | 14 |
| 1159 | sewer door | `sewer_door_update` | 3 |
| 1178 | platform that tilts | `seesaw_platform_update` | 4 |
| 1180 | curved gate | `curved_gate_update` | 1 |
| 1218, 1220 | crate for the jet: missiles, health | `ship_crate_update` | made by code |
| 1219 | parachute of a crate | `ship_crate_parachute_update` | made by code |
| 1231 | Psytcopus | `psytcopus_update` | 7 |
| 1297 | its energy sphere | `energy_sphere_1297_update` | made by code |
| 1242 | jet | `jet_fighter_update` | 1 |
| 1246 | Puffoid | `puffoid_update` | 126 |
| 1248 | two boards that fold out; a board is 1247 | `two_door_gate_update` | 6 |
| 1264 | front of an oil tanker | `oil_tanker_front_update` | 4 |
| 1265 | link of an oil tanker | `oil_tanker_link_update` | made by code |
| 1524 | drop from a link | `tanker_drop_update` | made by code |
| 1319 | Blarg ship | `FlyingCraftUpdate` | 52 |
| 1350 | skill point for the oom-oom boxes | `cleared_group_dialogue_update` | 1 |
| 1859 | lamp; broken 1860, its pieces 1861 | `Pokitaru_BreakOnHitUpdate` | 29 |
| 1903, 1919 | the green pools and falls | `green_pool_update`, `green_falls_update` | 1, 1 |

## Order of events

The missions, by their texts (data): check out the resort; help the resort owner; buy the Thruster-Pack from Bob; destroy
the Blarg ships (known once the hero has the Thruster-Pack); go through the sewers; bring the Raritanium
to the inventor, Fred.

1. The hero finds the resort owner on the beach and leads them over four pieces of land to the round building. Two
   boats and the fan bridge are on the way.
2. The owner is safe there and opens the curved door to Bob's shop. They ask the hero to shoot down the Blarg ships.
3. Bob sells the Thruster-Pack (2000 bolts, data). It opens two locks (1179): one for the bridge that builds itself,
   one for the curved gate, behind which the jet stands (data).
4. For the jet the hero needs the Pilot's Helmet. When all four oil tankers are gone the flight is won.
5. The owner gives the O2 Mask.
6. A teleporter leads into the sewers, with three doors, a pool for the Hydrodisplacer and Fred at the end. Fred
   trades the Persuader for the Raritanium that lies on Hoven.

`enum PokitaruProgress` lists what is kept in `gSpecialItems` when the hero leaves the level.

## Resort owner (114)

They follow the hero, but only while no enemy of their piece of land is within 10. When all are dead they run on alone
to its end (`OWNER_GOES_ON`), jump on the boat there, or wait for the bridge. `ResortOwnerVars` has for each of the
four pieces its edge (paths 31, 33, 38 and 38), its groups of enemies (5, 6 and 7; 8 and 9; 10; 11) and the cuboid at
its end (data).

- They stay inside the path of the land and walk round its holes, and jump over steps only in two cuboids.
- On a boat they run to their place, ride, and jump off at the landing.
- For the third crossing they wait until the fan bridge is out.
- Two checkpoints lie 500 under the level until the owner has come that far (data and code).

## Boats (1075)

A boat drives along its route (paths 12 and 30, data) only while the hero stands on it, and starts only when the owner
is there too. At the landing it waits until the Puffoids there cannot fight any more. The first boat then goes up like
a lift to the shore above it.

Puffoids of the groups 57 and 58 wait in the water for one boat each, invisible until it starts. They jump on the deck
when it passes, at most five at a time, and those still hidden are gone when the boat has arrived.

## Bridges, doors and gates

- **Fan bridge (1157).** A floor button (366, data) starts a scene in which four fans of six plates turn out of the
  rock.
- **Bridge that builds itself (1156).** After its lock (489, data) a scene shows arches, struts, hangers and the
  plates of the road come one after another.
- **Curved door (65)** and **curved gate (1180).** Leaves that turn aside round the middle of a round wall. The owner
  opens the door, a Thruster-Pack lock (488, data) the gate.
- **Boards (1248).** Six in a row, in the same cuboid. When the hero comes within 12, a pair of boards comes up out of
  the ground, turns down, and folds out to both sides.
- When the hero opened them on an earlier visit, the fan bridge and the curved gate are open from the start. The
  curved door and the sewer doors open again by themselves, and the scene of the bridge that builds itself plays again
  but can be skipped.

## Sewers

They are lower than 138. Water tiles (1158) fill them; the Hydrodisplacer moves one group of them between 137 and
132.36. The three doors (1159) open with the trespasser pads 356 to 358 (data). The platforms (1178) tilt to the side
on which the hero stands. Large, medium and small amoeboids live here; their code is in the shared files.

A teleporter (318) needs the triangle button. The one into the sewers leads straight to Fred once the mission of the
sewers is done. Fred is gone the next time the level starts after the trade.

## Puffoid (1246)

A fish with spines, with 2 health, that sees as far as 20 (data). `enum PuffoidState` has all states.

1. It stands, or wanders 1 to 3 round its home, until it sees the hero or a decoy inside of its area, at most 3 lower
   than itself.
2. It runs there, up to 30 degrees off to one side. Nearer than 12 it attacks: its body hurts whoever touches it.
3. It goes home when it has lost its target.

A hit with the wrench always throws it. One that is thrown out of its area, or lower than 222, where the sea is, is
gone. The Taunter calls it from 64 further away. The Suck Cannon can take it while it stands, runs, attacks or goes
home. One of the 126 swims round a path instead and puffs itself up when the hero is within 6 (data); it hurts nearer
than 4.

## Psytcopus (1231)

Stands at its place, turns to the hero, and within 24 makes an energy sphere between its hands and throws it. The
sphere grows in 20 ticks. Thrown, it flies for a second at most and explodes at whatever it meets. While it is still
held it goes away when its Psytcopus is thrown or dies.

## The jet (1242)

`JetFighterVars` and `enum JetFighterState` are in `include/pvars/jet_fighter.h`.

| Button | What it does |
|---|---|
| Square or L1 | guns, from two muzzles in turn |
| Circle or R1 | rockets, from four launchers in turn |
| Cross | boost |
| L3 | tighter turns |

In the first two versions of the game (US, PAL v1.00) Left changes between two places of the camera.

- **Start:** the hero, as Ratchet, touches it and presses Triangle. The screen fades and the flight starts 30 higher,
  with 10 rockets of at most 20.
- **Lock-on:** the target nearest the reticle has to stay there for 100 frames, then the rockets follow it.
- **Radar:** one pixel is 7. It shows the tankers.
- **Fence:** the flight stays inside of a round space, 256 to each side and 128 up from the middle of cuboid 30
  (data), and down to a height of 250. Within 10 of its edge the stick is taken over.
- **Hunters:** after 30 seconds, and then every 4, counted only while a tanker is in the picture, one of the four
  Blarg ships of group 56 comes after the hero, more of them the fewer tankers are left.
- **End:** when all tankers are gone the jet flies on for a moment, and the hero is back near the beach. The jet is
  hidden from then on. Without rockets the tankers are not counted, so the last one only counts once the jet has
  rockets again (a bug).

A shot-down ship leaves a crate with health or missiles, which hangs on a parachute. The jet takes it by coming within
4; it falls when the parachute is shot.

## Oil tankers (1264, 1265)

A front pulls eight links. Until the hero sits in the jet it flies round a far path (60 to 63), then on its near one
(52 to 55, data), with the Blarg ships of one group (52 to 55) spread along the same path.

- The links share 80 health. Each 10 cost one link. The last of the row takes the place of the one that was hit and
  breaks; the ones behind close the gap.
- With the last link the front breaks.
- After some points of the path links lose drops (1524) for a second, which fall into the sea and sink.

## Blarg ship (1319)

Flies round the path of its tanker, on one side of it. The code means to turn it round the path but throws the result
away (a bug of the game). Shot down, it comes back after a second when it is out of sight and the jet is 32 away. The
four hunters keep to a corner of the picture, 20 in front of the camera, and fire a shot every tenth frame, each
nearer to the hero.

## Skill points

- Number 18: three Blarg ships shot down with the Visibomb Gun (`update_moby_hit_stats_and_state` in
  `src/overlays/shared/homing_missile_and_water_sheet.c`).
- Number 19: none of the 21 oom-oom boxes of group 13 is left (data and code).

## The green pools

Meshes with textures that move, drawn over each other: a light green colour, ripples that fade away from the camera,
and layers that shine. Nothing of it is drawn while the camera is in the sewers. The sea is class 1111, in the shared
files.
