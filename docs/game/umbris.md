# Umbris's objects

The objects in `src/overlays/l07_umbris/taxi_platform.c`: taxi platforms, scenes, water, doors, enemies, and the parts
of the Snagglebeast fight that are mobys of their own. The boss, the mines and the turret are in
[umbris_snagglebeast.md](umbris_snagglebeast.md). The last sections are about `scene_mobys_and_trails.c` and four small
files next to it. Pvars that both files use are in `include/pvars/umbris.h`, the others
are in the C file.

Where facts come from: **(code)** read from the C, and so is all without a tag; **(data)** read from the placed mobys of
PAL v2.00; **(assumed)** a guess that fits. **(tested)** seen in the [running game](testing_in_game.md).

Times are in [ticks](README.md#words). A mission is done when its byte in `saved_mission_state` is
255. `umbris_mission_state_at_load` is a copy of these bytes, made when the level is loaded.

| Class | Object | Update | Placed |
|---|---|---|---|
| 38 | taxi platform | `taxi_platform_update` | 1 |
| 1474 | taxi platform of a mission | `mission_gated_taxi_platform_update` | 1 |
| 436 | scenes | `umbris_scene_progression_update` | 1 |
| 529 | ship, scenery | `InitEnvMappedMoby` | 3 |
| `MOBY_CLASS_MINE_GROUP` | leader of the diving mines | `mine_group_update` | 4 |
| 880 | shot of the machine-gun turret | `machinegun_turret_projectile_update` | made by code |
| `MOBY_CLASS_BOMBOMATIC` | Bombomatic | `bombomatic_update` | 8 |
| 882 | its bomb | `bombomatic_bomb_update` | made by code |
| 902 and 19 others | water tile | `WaterPlateUpdate` | 36 |
| 1013, 1014, 1064, 1065 | sliding door wing | `sliding_door_wing_update` | 2, 2, 1, 1 |
| `MOBY_CLASS_OCEAN_UMBRIS` | ocean | `ocean_umbris_update` | 1 |
| 1059 | Sharkigator | `SharkigatorUpdate` | 14 |
| 1069 | bridge plate | `bridge_plate_update` | 16 |
| 1080 | falling board | `falling_board_update` | 8 |
| 1046 | shock wave | `shock_wave_update` | made by code |
| 1049 | glow ball | `glow_ball_update` | made by code |
| 1128 | what rises after the fight | `boss_riser_update` | 1 |
| 1133 | round hatch that swings, 36 above the arena | `swing_gate_update_l07` | 1 |
| 1142 | ammo spawner | `equalizer_ammo_spawner_update` | 1 |
| 1552, 1789 | sparks and trails of the scenes | `cutscene_effects_update`, `cutscene_joint_trails_update_l07` | 1 of each |
| 1650, 1663, 1686 | mushroom, robot head, shell | `mushroom_update`, `robot_head_update`, `seashell_update` | 11, 7, 5 |

## Taxi platforms (38, 1474)

A platform takes the hero along a path of `umbris_paths`, 46 and 50. Its `duration` is 4 seconds (data); a trip takes
half a second more, because it needs the first second to get to its full speed. `Moby.command` says what it
does: `TAXI_WAITS`, `TAXI_TRAVELS`, `TAXI_SHRINKS`. At the end it shrinks for a second and is back at the start in full
size. The hero has to be 2 away from it before it takes them again. When it comes down on them it stops for half a second.

The one of class 1474 is only there when its mission was done before the level was loaded. At the end it waits until they
have left, and then shrinks.

## Scenes (436)

One moby goes through the story of the level, in `Moby.state` (`SCENES_*`). What was seen is kept in `gSpecialItems`,
entries 0x28 to 0x2A.

1. On arrival scene 0 plays, once.
2. In the cuboid of the arena (20, data) scenes 1 and 2 play, once, with the boss hidden. Then the boss is shown and
   its music starts.
   On later visits this goes on at once, from anywhere, so the boss music is asked for even when the boss was beaten.
3. When the boss is gone and the hero is in another cuboid (29, data), scene 3 plays, then movie 8 and scene 4.
4. Planet Batalia is unlocked, the game is saved, and the ship flies there.

## Mine groups

An unseen moby moves the goals of its diving mines round a closed path, at 7 per second and 4 apart. The four groups
have 7, 10, 7 and 7 mines (data). A mine that is dead could come back after `linger_time`, but it is -1 in all four
(data), so dead mines stay dead. A group can also be a target that makes all its mines explode; here none can be hit
(data).

## Bombomatic

A turret that spins at 1020 degrees per second. It fires for 3 seconds, a bomb every 7 ticks, and waits for 2. The bombs
come from the barrel that is best for the direction. The direction is that of a target within 20, or a random one. The
distance is always random: 3 to 11 ahead and up to 2 to the side. It has 2 health (data), and bombs of its own kind do
not hurt it.

## Water

The level has 36 tiles in 20 classes (data), and each is moved by a moby. A group of tiles goes between `high_z` and
`low_z` together: the first tile gives its command to the others. The Hydrodisplacer sends the command to rise or sink
(`hydrodisplacer_update`). Tile 0 also sets up all the tiles and has them drawn. A flood that rises to height 54 is in
the code, but no tile has it (data).

## Doors

Two wings slide apart, by 1.5 to 1.75 (data). Each looks at the state of a switch, the timed pads of class 886 (data):
state 7 opens it, when all pads were pressed. The code can also close a door, but `close_state` is -1 or 0 (data), and
the pads never go back to 0. When its mission is done, or without a switch, or when the switch is gone, it opens at
once.

## Sharkigator (1059)

It lives in a pool whose water can go away. Each frame `classify_sharkigator_water_height_gap` measures the water
between the ground and the tile it belongs to, and that depth is its `command`:

| Depth | Command | What it does |
|---|---|---|
| above 0.68 | `SHARK_WATER_DEEP` | swims, chases the hero, and kills them when it reaches them. No weapon hurts it |
| between | `SHARK_WATER_LOW` | walks, and bites for 1 damage |
| below 0.41 | `SHARK_WATER_NONE` | lies on the ground |

Two tables, one of states and one of animations, say what to do when the depth changes. It has 2 health (data).

It attacks a hero who is in its detect path, and stays in its bounds path. While it has nothing to do it goes about at
random, turns by 20 degrees at a time until the way is free. When its timer is over it turns towards its guard point,
and rests as soon as it faces that way or is in the cuboid of that point. In the water only one of a group attacks at a
time.

| State | Name | |
|---|---|---|
| 0 | `SHARK_STARTS` | |
| 1, 2 | `SHARK_FLOATS`, `SHARK_SWIMS` | deep water, no hero |
| 4 | `SHARK_CHASES` | until it is 3 away |
| 5 | `SHARK_LUNGES` | its head goes to the hero, who dies |
| 6 | `SHARK_SWIMS_OFF` | with them |
| 7, 8 | `SHARK_STANDS`, `SHARK_WALKS` | low water, no hero |
| 9, 10, 11 | `SHARK_WALKS_TO_HERO`, `SHARK_BITES`, `SHARK_AFTER_BITE` | |
| 12, 13, 14 | `SHARK_IS_THROWN`, `SHARK_IS_HURT`, `SHARK_DIES` | after hits |
| 15, 16, 17 | `SHARK_LIES`, `SHARK_LIES_DOWN`, `SHARK_GETS_UP` | when the water goes or comes back |

## Bridge plates (1069)

Three bridges of 5, 6 and 5 plates cross the pits of the arena (data). A plate that carries the boss gets
`PLATE_IS_LOADED`. The middle one then sends `PLATE_MUST_FALL` to its whole bridge. Each plate shakes for its own delay
(middle 0, others 5 or 10 ticks, data) and falls; the middle one also sends the boss into its pit.

A plate that floats waits 15 below until the boss climbs out. Then it comes up to `float_z`, 34.5 (data), and sways. It
sinks slowly and tilts while the hero stands on it, so they can use it to leave the pit (assumed).

## Falling boards (1080)

A board lies up to 2 degrees crooked. It shakes for 30 ticks when the hero steps on it, then falls. It is deleted below
height 2 and does not come back.

## Attacks of the Snagglebeast

- **Shock wave (1046)**, from a stomp: a ring that grows from 1 to 25 at 8 per second. It is drawn as 10 bands. It hits
  what the ring goes through, for 1 damage, unless that is above it.
- **Glow ball (1049)**, from a throw: 21 of them, one every 9 ticks, from one hand after the other. A ball grows to 3
  times its size and explodes where it hits.
- **Sweep beam**: drawn by `draw_snagglebeast_sweep_beam`. It leaves fire where it meets the ground, and four more
  from the last place towards this one, always 0.2 apart.
- **Light**: the boss has one light. An attack that is not its owner takes it over
  (`configure_timed_point_light`), and `update_timed_point_light_color` fades it.

## Around the arena: riser, hatch, ammo

- **Riser (1128).** Goes up by 9, at 0.6 per second, when the Snagglebeast gets to `SNAGGLEBEAST_DIES` (data). It is
  a rounded metal door, 9.75 wide and 7.45 high (data: the model). The code can also bring it back, but the boss never has the state for that again. When the
  mission was done before the level was loaded it stays down.
- **Swinging hatch (1133).** Lies 36 above the arena, where the scene of the boss plays (data). Held level until the
  scenes get to `SCENES_FIGHT_STARTS`. Then it falls and swings like a pendulum until it hangs down. The way back does not work: its step is 30 radians, where degrees were most likely meant,
  and the test for the end is the wrong way round. No state of the scenes asks for it.
- **Ammo spawner (1142).** Works once, when the hero comes into its cuboid above the arena. The Bomb Glove, the Blaster and
  the Glove of Doom each get what is missing, and at least a quarter of the most they can have (data). It lies in three
  parts (and a rest) on path 44, which goes round the arena, not within 12 of the boss. From piece to piece it is the random
  distance of the first one, and 2 to a tenth of the path more each time. A weapon with full ammo gets none.

## Things that break (1650, 1663, 1686)

A hit with any damage breaks a mushroom, a robot head or a shell. Each leaves some bolts and three pieces; the first
two also leave a rest of another class. What is left of a robot head (1677) has the same code, so it could be broken
again and again, with bolts each time (assumed: if it can be hit).

## Drawing in the scenes

- Class 1552: sparks round the Infobot in scenes 3 and 4. In scene 2 a burst from four joints of actor 7 at frame 2698,
  and of actor 6 at frame 2766.
- Class 1789: three trails of sparks from an actor in scenes 1 and 2.
- `register_level07_moby_draw_callback` (`moby_draw_callback.c`): the ship mirrors its surroundings in scene 4.

After scene 4 `uncover_map_rectangle` (`menu_cache_entry.c`) uncovers a piece of the map, 86 by 60 points.
`l07_draw_level_sky` (`variants.c`) draws the sky: three shells, the last of which turns, with particles. `is_first_moby_in_group`
(`moby_group_first.c`) tells a water tile whether it leads its group.
