# Hoven's objects

Level 12, a base of the Blarg in the snow, where the bomb called the Planetbuster is. The hero shoots down the ship
that carries it, gets the Raritanium for Fred from the miner, and can buy the Hydro-Pack. The code:

- `src/overlays/l12_hoven/water_grid_and_troopers.c`: the water, the anklebiters, the flying platforms, the miner and
  Edwina, the Blarg troopers, the helicopters and the crane arms.
- `src/overlays/l12_hoven/moby_heading_moves.c`: helpers: walk on, is an enemy near, what a moby holds, path lengths.
- `src/overlays/l12_hoven/reservoir_turret_planetbuster.c`: the water reservoirs, the electric arcs, the turret, the
  homing mines, the ship with the Planetbuster, the barriers, the lamps, and the hints and one skill point.
- `src/overlays/l12_hoven/jittered_quad_layers.c`: how a barrier is drawn.

Where facts come from: read from the C if there is no tag; **(data)** read from the placed mobys, paths and texts of
PAL v2.00; **(assumed)** a guess that fits. Nothing was tested in a running game. Distances are in metres, one unit of
the game. Times are in [ticks](README.md#words).

| Class | Object | Update | Placed |
|---|---|---|---|
| 19 | square of water | `hoven_water_tile_update` | 16 |
| 238 | anklebiter | `hoven_anklebiter_update` | 71 |
| 240 | flying platform | `HovenPlatformUpdate` | 8 |
| 282 | miner; the drill is 287 | `miner_update` | 1 |
| 293 | has the reflecting surfaces drawn | `effects_draw_trigger_update` | 1 |
| 294 | Blarg trooper | `blarg_trooper_294_update` | 40 |
| 326 | Blarg helicopter | `blarg_helicopter_326_update` | 8 |
| 409 | its shot | `HovenShotUpdate` | made by code |
| 328 | Edwina; their two things are 406 and 1217 | `edwina_update` | 1 |
| 336 | small helicopter | `helicopter_336_update` | 11 |
| 339 | crane arm | `crane_arm_update` | 9 |
| 346 | sparks round the Infobot in the last scenes (assumed: the class) | `infobot_sparks_update_l12` | 1 |
| 384 | water reservoir | `water_reservoir_update` | 3 |
| 422 | hints and a skill point | `hoven_hints_and_skill_point_update` | 1 |
| 1259 | light with an electric arc | `electric_arc_light_update` | 18 |
| 1267 | turret | `hoven_turret_update` | 1 |
| 1269 | homing mine | `HovenHomingMineUpdate` | 20 |
| 1281 | what the mines come out of | `homing_mine_spawner_update` | 4 |
| 1274 | ship with the Planetbuster | `planetbuster_ship_update` | 1 |
| 1272, 1273, 1275 to 1279 | its hull, barrels (1277) and guns (1278) | moved by the ship | 16 |
| 1280 | the Planetbuster | moved by the ship | 1 |
| 1345 | electric barrier | `electric_barrier_update` | 3 |
| 1404 | starts a scene | `hoven_scene_trigger_update` | 2 |
| 1862 | lamp; broken 1863, its pieces 1864 | `hoven_lamp_update` | 31 |
| 1901 | water with moving textures | `hoven_scrolling_water_update` | 1 |

## Missions

By their texts (data): destroy the Planetbuster; explore the icy wastes; buy the Hydro-Pack from Edwina. The first one
opens the way to Gemlik (level 13).

- **The miner (282)** gives the hero the Raritanium at the first talk (`gSpecialItems[1]`). Fred on Pokitaru wants it.
- **Edwina (328)** sells the Hydro-Pack.
- Each of the two sets a checkpoint, cuboids 51 and 52 (data).
- **Scene triggers (1404)** start the scenes 0 and 6 (data), each once in a game.

## Water (19) and reservoirs (384)

Three reservoirs hold water for the Hydrodisplacer. `Moby.command` says what one is: 1 empty, 2 full; and what it
should do: 4 fill, 8 drain. For 105 ticks drops fly up or down in it, and its surface moves at 6 per second to 3 above
the moby (full) or 1 below it (empty). Only the Hydrodisplacer gives these commands, also to the squares of water.

The 16 squares make one pool. When one gets the command 4 all rise by 5. A platform (240, kind 4) floats on one of
them. The other water (1901) is only drawn: ten meshes while the camera is in cuboid 85 (data), and five meshes with
two layers of texture always.

## Anklebiter (238)

A small animal on two legs, with 2 health (data).

1. It wanders round its home until the hero, or a decoy, is within 12. Many are buried in the snow and dig themselves
   out; a few drop in from above.
2. It runs there from side to side, and bites.
3. One that sees or feels something tells its whole group.
4. It goes home when the target is too far away. At the edge of its area it is held back, and goes home when it is
   stuck there.

A Taunter lets it see 20 far for four seconds. Some hit themselves now and then while they are out of sight, from 15
seconds after they came up, as long as 4 or more of their group are left.

## Blarg trooper (294)

It waits until its target is near and tells its group. Some come along a path first. From 5.5 away it aims, shoots and
rests. Some are hidden until then, and are deleted when the camera would see them appear. The Morph-o-Ray can change
it. The shots of other troopers do nothing to it.

## Helicopters (326, 336)

- **Blarg helicopters (326).** Three come when the hero is in their cuboid, five while the hero is in the turret
  (data). One comes along its path, shoots four times, goes to the other end of a second path and shoots again. A hit
  pushes it back for a second. The Devastator and the turret always destroy it.
- **For the turret.** They come back after they burst. The more often the hero has tried, the later they come the
  first time and the less they shoot.
- **Small helicopters (336).** They fly round their paths. Any hit makes one burst; after 500 ticks it is back where
  the camera does not see it.

## Platforms (240)

`enum FlyingPlatformKind`: round a path; to and fro between two points, level or on its edge; hidden; or floating on
the water. One can wait until a group of mobys is dead, or until another moby is gone. It leans to the side where the
hero stands.

## Electric arcs (1259) and barriers (1345)

The lights stand in pairs and swing between the first two points of their paths, face to face. One of the two has four
arcs, which start straight and bend for 45 ticks, at different times. What hurts is the straight line between the two.
The arcs are off, and hurt nobody, while the hero is more than 64 away, or the camera in the cuboid of the light (61
or 62, data).

A barrier goes away when its timed pad (886) is done. Its mission is done then, so it stays away.

## The turret (1267) and the Planetbuster

1. The turret sinks 1.2 while the hero is within 7, and turns its back. A hero within 1.3 of its middle who has been
   on the ground for more than 15 ticks gets in.
2. The ship waits over the start of its path (89, 200 points, data), higher while the hero is below or behind the
   base. With the hero in the turret, or in cuboid 27 near it (data), it flies along the path and shoots, and stops
   near the end of it.
3. The turret has 200 health; a shot of a helicopter takes 3, one of a gun of the ship 1. The stick turns it, Circle
   or Square shoots, every 20 ticks at most.
4. The ship has five guns with 10 health each. A hit on a gun takes 1, on the part below it 0.2, at most every 20
   ticks. Only hits from the turret count. With each gun a part of the hull comes off.
5. When the last gun is gone the camera shows how all parts fall, for a moment. Then come a scene, a movie, the way to
   Gemlik, another scene, and the game is saved.

`hoven_turret_attempts` counts how often the hero got in; giving up with more than half of the health does not count.
It makes the fight easier:

| Attempts | What changes |
|---|---|
| from 4 | the guns of the ship aim worse, and worse up to 8 |
| from 1 | each shot of a gun comes one tick later per attempt, up to 11 |
| from 16 | a shot of a helicopter takes 2 health instead of 3 |
| more | the helicopters come later the first time and shoot less |

Without the turret the guns shoot at a hero within 80 of the ship and 4 of its height, once the ship has stood for 20
seconds with the hero not far away, or at once when the hero hits one of them.

The HUD is a frame with a dial of 32 pieces for the health. The two needles round the middle of the picture turn with
the turret, and go from green to red while a target is in the middle.

In the code, a gun of the ship and the part that it stands on belong together by
`planetbuster_maximus_gun_part_slots`; parts that fall are in `planetbuster_detached_part_ids`. Number 17 stands for
the ship itself in both.

## Homing mines (1269, 1281)

A flat, six-sided thing opens when the hero is within its range, 7 to 18 (data), and at most 3 above or below it. A
Taunter adds 5 for three seconds. Its mines come out one by one, every 40 ticks. Then it shuts for good.

A mine rises for half a second and, from the middle of that on, flies to its target at up to 5.75 per second. Within 7
it comes from 40 degrees to one side, each mine from the other side than the one before. It bursts when it touches
something, and any hit but one of another mine destroys it.

## Hints and skill points

- Number 20: none of the anklebiters of group 56 is left (data and code).
- Number 21: five small helicopters shot down on foot.
- Hints of class 422: how to hover, near cuboid 41 (data); how to go sideways while hovering; and how to use the
  Hydro-Pack.
