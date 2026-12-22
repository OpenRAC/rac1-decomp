# Bugs of the original game

Mistakes that Insomniac's own code has. The decompilation keeps them, since the code must match, and a port that wants to
play the same has to keep them too. This page is a selection, sorted by what they do. **All** of them (about 350) have a
`BUG` comment beside the code:

```sh
grep -rnw "BUG" src include
```

(assumed) means that it looks like a mistake, but what was meant is a guess. All of this was read in the code; nothing was
tried in a running game. A name in brackets is the function to look at. "50 Hz" and "60 Hz" are the two speeds of the
PAL version ([gameplay.md](gameplay.md#frames-and-time)).

## Movement and camera

| What happens | Where |
|---|---|
| The path that the game predicts for a fall counts gravity twice, so with a turned gravity its test line hardly bends | `hero_landing_time.inc` |
| When gravity does not point straight down, the height of the hero later on is only a rough guess | `predict_hero_trajectory_z` |
| The swing of the Swingshot compares an angle in radians with 90, so one branch never runs | `hero_update_movement.inc` |
| The arms should reach further for a wall that is already near, against flicker; that reach is never used | `lift_hero_arms_near_wall` |
| A near target of low priority can beat one of high priority | `update_hero_target_tracking` |
| Automatic aim: after the first target it finds, the angle of the others is measured from that one | `select_auto_aim_target_moby` |
| The yaw between two camera places jumps by a full turn where it wraps | `compute_spherical_offset_from_positions` |
| The text for a trick counts turns where degrees were meant (assumed), so one turn gives "1 Flips" | `draw_trick_combo_hud` |
| Drops of a splash start a little off: x is used where y should be | `emit_hero_surface_effect_burst` |

## Time, and differences between 50 and 60 Hz

| What happens | Where |
|---|---|
| The play time of the save runs four percent fast at 50 Hz | `count_play_time` |
| Drek's red lock: its time is scaled twice, so 60 seconds are 50 at 50 Hz | `drek_final_boss_robot_update` |
| The homing rocket of Kerwan bursts too soon at 50 Hz, for the same reason; the horns of the ships sound more often | `spawn_homing_rocket`, `update_ship_horn` |
| A rocket on the hoverboard track should come back after 300 ticks. That does not fit in a byte: at 60 Hz it is back after 44 frames, at 50 Hz after 250 as meant | `process_hero_race_object_interactions` |
| Dust can turn back in the air at 50 Hz | `update_dust_particle` |
| In a scene of Veldin 2 the glow, beam and flash of the Deplanetizer start wrong and end too soon at 50 Hz | `scene_effects_update` |
| The time of a weapon's last use is counted in units of 14.4 seconds instead of 10 at 50 Hz | `COUNT_USE` |

## Weapons, items, bolts and help

| What happens | Where |
|---|---|
| The nanotech vendor refuses a hero who has exactly the price | `nanotech_upgrade_vendor_update` |
| When 301 to 351 bolts a minute were found, the next drop of a moby whose mission is done is a single bolt | `spawn_randomized_bolt_drop` |
| Of two values to choose from it takes the one that is further away, not the nearer one | `spawn_randomized_bolt_drop` |
| The help that tells to try a weapon should wait when it was used lately; it looks at the wrong row and does not | `help_hints_update_l02`, `help_hints_update_l04`, `help_hints_update_l05` |
| Drowning, and a hard press of Cross under water, save the time and level of a use even when it does not count | `COUNT_USE` in `hero_enter_state.inc`, `hero_update_movement.inc` |
| The flame of the gold Pyrocitor should have swapped colours too; only its pictures are different | `spawn_flame_particle` |
| The default speed of the Visibomb is divided before it is taken off (assumed) | `visibomb_missile_update` |
| A mine of Kerwan, and the Mine Glove, make more debris the further away the camera is (assumed) | `mine_layer_mine_update` |
| Pieces that break off ignore the gravity they are given | `SpawnBreakFragment` |
| The last row and column of a map are never uncovered | `reveal_map_around_position` |
| A failed save of the data of a level gives the error number of loading when the card has no format or the error is not known | `memcard_update_state` |

## Mobys that walk, fight or are hit

| What happens | Where |
|---|---|
| Looks for the ground with the two step heights swapped | `MobySteerToward` |
| Can walk backwards for some frames | `walk_moby_to_place` |
| On a path without a ring it cannot go back from the last point: it jumps to the first | `sample_path` |
| Turns less the nearer the hero is | `update_object_wander_movement` |
| A hit while the colour of the last one goes back makes the colour jump | `StartColorFade` |
| An angle below -180 degrees is not brought back | `normalize_angle` |
| Hits round a point give the flags as the damage | `hit_mobys_around_moby_point` |
| The electric beam of the plasmabots hurts while it is off (assumed) | `electric_beam_update` |
| A shot of a sentrybot does not stop at walls or after its time | `sentrybot_projectile_update` |
| A scoutbot on its way home with no ground below it stays in that state (assumed) | `scoutbot_update` |
| Fog of the electric water goes along with a hero who leaves the water early (assumed) | `electric_water_update` |
| Doors and bridges mix up the sounds of their ends | `door_update`, `bridge_update` |

## By planet

| Planet | What happens | Where |
|---|---|---|
| Novalis | The bomber stops its search at the first target that is hidden | `bomber_jet_update` |
| Kerwan | The mine layer always flies away from the hero, whatever side the hit came from | `handle_mine_layer_damage` |
| Kerwan | Only the first robot that is left on the train is hidden (assumed) | `metropolis_train_locomotive_update` |
| Kerwan | A ship that was shot down stays away for good when the camera sees its place at the moment it should come back (assumed) | `update_ship_hit` |
| Rilgar | A hit that counts but has no damage destroys an Extermitank: the same bomb or strong shot, again within 30 ticks | `handle_extermitank_hits_and_sync_children` |
| Rilgar | A taunted tank sees less far, not further (assumed) | the same |
| Rilgar | A race that is started again asks for the music of the level (assumed) | `hoverboard_girl_update` |
| Blarg Station | The first pause of the gas vents is too short | `toxic_gas_vent_update` |
| Umbris | The music of the boss starts far from the arena, on every visit after the boss scene | `umbris_scene_progression_update` |
| Umbris | The shake of a shock wave grows again from 30 units on | `spawn_shock_wave` |
| Umbris | Only some Sharkigators ever splash, and a lunge can start at a wrong place, where the Sharkigator is deleted | `SharkigatorUpdate` |
| Batalia | The skill point for the bomber tanks needs only the first two (assumed) | `update_bomber_tank_damage_and_aim` |
| Batalia | The bolt thieves look for a class of bolts that the level does not have, so they never take one | `build_bolt_thief_target_list` |
| Batalia | With mirrored levels the ships in the radar of the cannon are not mirrored; the rockets are | `draw_batalia_cannon_hud` |
| Orxon | The upper half of a force field does not hit (assumed) | `hit_mobys_in_force_field` |
| Orxon | A bomb does not hurt what it touches before it explodes | `bomb_938_update` |
| Pokitaru | The flight cannot be won while the jet has no rockets: the tankers are not counted then (assumed) | `update_ship_lock_on_target` |
| Pokitaru | The jet takes a crate from any height, far above or below it | `ship_crate_update` |
| Hoven | The third animation of the anklebiters is never chosen | `select_hoven_anklebiter_pursuit_animation` |
| Gemlik | A hover fighter only goes up and down | `hover_fighter_update` |
| Oltanis | Catching the shuttle again while it speeds up makes it jump to its normal speed | `swing_shuttle_update_l14` |
| Oltanis | A taxi can start from the wrong stop (assumed) | `taxi_update_l14` |
| Quartu | One enemy outside is enough for a door to close | `swinging_door_update` |
| Quartu | The rocket of an Ultramech always starts level | `ultramech_unlimited_update` |
| Kalebo III | The skill point of the grind rail can be had without staying on the rail (assumed) | `grindrail_skill_point_update` |
| Fleet | Turrets are always in the middle of the radar | `select_fighter_jet_target_and_draw_contacts` |
| Fleet | A robot dog that watches does not calm down by itself | `robot_dog_1382_update` |
| Veldin 2 | Drek does not chase the hero by distance: it is measured to another arena. Drek only chases after a slam on the red lock | `choose_drek_boss_attack` |
| Veldin 2 | A slam with the Thruster-Pack anywhere closes every open green lock | `thruster_pack_lock_green_update` |

## Important for a port: memory that is read or written by mistake

On the PS2 these do no harm, or give the same odd result each time. On another machine they can crash or act
differently.

**Values that nothing has set**

- `update_hero_item_rotation_from_history`: the sums start with what was left on the stack.
- `drek_final_boss_robot_update`: a speed that comes from a vector without a value (assumed: the robot's place was meant).
- `steer_swarm_member` (Eudora): the distance to a place that nothing sets.
- `airship_part_update` (Gaspar), `gunship_part_update` (Batalia), `gadgebot_teleport_pad_update` (Orxon),
  `process_gadgebot_interaction_candidate`: sparks and drops get left-over speeds.
- `robosquawker_update` (Gemlik) and `chomper_update_l09` (Gaspar, assumed): a target that was not set yet.
- `call_with_stack_grid` (Aridia): takes a number from the register where the caller happened to have it.
- `particle_create_kill.c` and `partproc.c`: a new particle is cleared only in part and keeps values of the one before.

**Places outside of a table**

- `allocate_moby_animation_slot`: with all six slots in use it takes the memory behind the last one.
- `thruster_pack_lock_red_update`, `update_moby_hit_stats_and_state`: a text number is used as a row of `help_records`.
- `swingshot_versatarget_update`: with a guard and no mission it reads the last byte of the level before.
- `containment_tube_update`, `Level6_UpdateHelpHints` (Blarg Station), `tracked_group_watcher_update` (Gemlik), `sentrybot_update`
  (assumed): a moby number of -1 reads in front of the mobys.
- `update_planetbuster_maximus_glow_color` (Hoven): the same, but it **writes** there.
- `fred_pokitaru_update`: a checkpoint of -1 gives Fred a place from in front of the cuboids.
- `boss_riser_update` (Umbris): with mission 255 it reads behind the end of the mission table.
- `load_level_gameplay`: copies 144 bytes for parts that are 128 long.
- `update_debug_menu`: compares numbers of two samples.
- `metal_detector_update`: a matrix does not fit in its place and goes over the next one, which is not needed any more.

**Null pointers and loops without an end**

- `CarriedMobyUpdate`, `Npc_TryStartDialog`, `compute_hit_response`, `handle_extermibot_hits_and_update_targeting`: use a pointer that can be 0.
- `bomb_glove_update`: a bomb that was deleted is still moved along.
- `copy_memory_aligned`, `copy_memory_by_alignment`: with a size of 0 they do not stop.
- `activate_test_dummy_group`, `open_sliding_doors` (Kalebo III): a moby of another class in the group would hang the game. None is placed.

## A new one

Write `/* BUG: what is wrong and what it does */` beside the code, `BUG (assumed)` when it is a guess, and a line on the page
of the planet or system. Add it here when a player can notice it, or when it matters for a port.
