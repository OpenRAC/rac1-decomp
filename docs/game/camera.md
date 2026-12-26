# Cameras

Where the camera code is, the state it owns, and what happens in a frame. The layouts are in
[`include/structs/camera.h`](../../include/structs/camera.h). Names are the current ones; when a name does not say
what the function does, the table below does.

## How it works

A level has up to 48 cameras (slots). Each has an id, a type, a priority and a rule for when it may take over
(`CameraInfo.activation`). Slot after slot is asked every frame, and the last one that beats the current camera
becomes current. Its type then moves it, and the view of the game goes to it at once or in a blend.

`update_camera` (in a level `Camera_UpdateFrame`) does this, once a frame:

1. Fades the screen in (`gFade`), picks what the camera can collide with, and tracks the hero (`gCamera.follow`).
2. `UpdateAllCameras`: the `exit` hook of the current camera, the choice, `switch_active_camera_record` when it
   changed, then the `update` hook, and the queue of functions for after the camera.
3. Starts a blend when the switch asked for one, and steps the one that runs. Without a blend the view is the place
   and the axes of the camera. While the debug camera is on, the view does not follow the camera; a blend still runs.
4. Adds both shakes, tests whether the eye is under water, and sets the fog of the area.
5. In a mirrored level the side axis of the view is turned round.

With the vendor open (`GAME_MODE_VENDOR`) blends are cut short. When it was opened with the PDA, the camera is not
updated at all.

### Camera types

The id of a camera is also its type: `camera_types` (record `camvtbl`) has a row for each id in the level.

| Id | Update | What | Levels |
|---|---|---|---|
| 0 | `follow_camera_update` | behind the hero | all |
| 3 | `rail_camera_update` | follows a rail or path | 01, 05, 08, 16, 17 |
| 4 | `update_first_person_camera` | first person | all |
| 5 | `update_camera_pose_with_optional_collision` | held in place by a script (`PoseCameraState`) | all |
| 6 | none | orbit camera (`OrbitCameraState`), moved by a script; no shake, no water test | all |
| 7 | `update_target_tracking_camera` | keeps a target in view (`TargetCameraState`) | all |
| 14 | `fixed_view_camera_update` | one level only | 03 |
| 19 | `update_path_flythrough_camera` | flies along a path (`PathCameraState`) | 10, 13, 14, 15 |
| 20 | `update_race_intro_camera` | the same, before the grind race | 14 |
| 21 | `update_race_camera` | the grind race (`RaceCameraState`) | 14 |

Ids 1, 17, 18, 22 and 23 have an empty update function too. Id 8 (levels 05 and 16) is the camera of the hoverboard, with
a state of its own (`HoverboardCameraState`): see [rilgar.md](rilgar.md#hoverboard-camera-id-8).
`config/overlays/names.tsv` lists the function of each as `UpdateCamera_<id>`. For id 8 it gives `func_00202790`: that one
only calls two others, so its code looks the same as an unrelated function of the lights.

### The camera behind the hero

Id 0 is the camera of nearly all play. It turns around a point above the hero, the *orbit's centre* (2 above), and
looks at another one, the *point looked at* (1.5 above). The *offset* goes from the centre to the camera; 4.64 is its
normal length. All of it is in `FollowCameraState`, and `follow_camera_update` runs these steps each frame:

| Step | What it does |
|---|---|
| `apply_follow_camera_translation` | moves and turns with the platform that the hero stands on |
| `follow_camera_apply_overrides` | asks for what the state of the hero needs: another distance on a ledge, in the water, as Clank |
| `follow_camera_springs` | works out the target from the hero, and eases the centre and the point looked at after it |
| `follow_camera_auto_turn` | the offset trails behind the hero when the hero moves |
| `follow_camera_read_stick`, `follow_camera_turn_and_pitch` | turns by the stick, or by what a script asked for while the stick is at rest |
| `follow_camera_avoid_mobies` | keeps out of walls, and keeps the hero in sight |
| `follow_camera_orbit` | eases the offset and places the camera; it pulls back when the hero runs toward it |
| `follow_camera_build_view` | turns the camera to the point looked at |
| `follow_camera_approach` | eases distance and heights, and clears all requests |

**Jumps.** The camera should not go up and down with each jump, so `CamAttach_UpdateMode` picks a
`FollowCameraMode`: follow the height, hold it, or move evenly to a new one. In a fatal fall the camera stays where it
is and looks after the hero.

**Requests.** Level code changes the camera with setters: `follow_camera_set_distance`, `follow_camera_set_height`,
`set_follow_camera_angle_blend_from_direction` and others next to them. A request counts for one frame; who wants to
keep it asks again in each frame. When nobody asks, the camera eases back to its defaults.

**Walls.** `follow_camera_avoid_mobies` runs these tests:

1. Mobys of a few big classes push the camera aside by one degree. Other mobys near the line to the camera are hidden from the tests.
2. A sweep of growing spheres from the centre to the camera turns the offset past what it hits
   (`resolve_follow_camera_orbit_path_collisions`). Then the end point is pushed out of walls and camera volumes
   (`resolve_follow_camera_endpoint_collisions`).
3. `pull_in` says how much closer than normal the camera is. It goes back out slowly.
4. A crate between the hero and the camera breaks. When the hero is out of sight for 30 ticks, the camera system
   starts again.

Camera volumes (`CameraVolume`) are places in the level that the camera stays out of. A grid of 64 by 64 cells, each 16
units wide, says which are near. The test knows four shapes, but pushing the camera out takes each for a sphere.

### Cameras that only steer it

Swing cameras (`volume_camera_swing`) and aim cameras (`volume_camera_aim`) are slots of the level that never become
the current camera: their check hook does its work and then answers no. While the hero is in their volume they send
requests to the camera behind the hero. Only one can have it at a time (`try_select_follow_camera_volume`; the higher
priority wins).

- A swing camera turns the view toward an angle, and asks for a distance and height, all from the level data. The turn
    gets faster for 200 ticks. `SwingCameraType` has the variants: once or again and again, at once, on a zipline or a rail, with the stick locked.
- An aim camera starts the view at its own place and then keeps that distance and height from the hero, until the hero
  leaves the volume. L1 or L2 ends it.

### First person, pose, orbit and target

- **First person** (4): `first_person_camera_check` lets it start once the hero has asked for it long enough. Until then
  the camera behind the hero turns to the hero's back. Some camera volumes do not allow it.
- **Pose** (5): `pose_camera_start` sends the view to a place and an angle, `pose_camera_end` lets go. `PoseCameraMode`
  says how it gets there: at once, in a line, around the hero, or on springs.
- **Orbit** (6): `start_orbit_camera` cuts to a camera around a moby. Yaw, pitch, distance and two angles of
  the view each have a spring (`OrbitCameraState`).
- **Target** (7): behind a hero who swings from a Swingshot target or is pulled to it.

## 1. Where the code is

| File | What | C functions |
|---|---|---|
| `src/game/gameplay/camera.c` | the executable's camera unit (`camera.cpp`, text 0x1EC038-0x1EDFF8) | 22 |
| `src/overlays/shared/camera_switch_and_update.c` | the level copy, shared by all 19 levels (canonical addresses in level 00) | 15 |
| `src/overlays/shared/follow_camera.c` | the camera behind the hero; before it a few objects that have nothing to do with it | |
| `src/overlays/shared/follow_camera_angle_blend.c` | one function of it, in a file of its own for `-fno-schedule-insns` | 1 |
| `src/overlays/shared/camera_modes_and_scripts.c` | the hooks of the types 0, 4, 5, 6 and 7, the swing and aim cameras, and sound emitters | |
| `src/overlays/shared/level_camera_setup.c` | `setup_level_cameras`, in a file of its own for `-fno-force-mem` (build-fidelity.md, "Flags") | 1 |
| `src/overlays/shared/camera_update_callbacks.c` | `register_camera_update_callback` (canonical in level 02) | 1 |
| `include/structs/camera.h` | the layouts below, offsets checked at compile time | |

The executable's `main` only runs before the first level loads; each level carries its own build of the game program
([architecture.md](architecture.md#2-level-overlays)). So there are two copies of the camera code and of its state:

- the executable's, at `D_00187040` and friends (`src/game/gameplay/camera.c`);
- the level build's, at `D_L00_00166D80` and friends in level 00 (other levels pack it elsewhere: level 01 at
  `D_L01_00167180`, level 02 at `D_L02_00167300` ...). Shared level code names the level-00 symbol and the build
  places it per level.

Some functions exist only once and both copies call them by their executable name (the catalogue's `exe` kind:
`func_001EC270`, `func_001EC2B8`, `func_001ED818` ... in level code mean the level's copy of that function).

Level code reaches the small data 0x40 below the executable: `D_0015F08C` (exe) is `D_L00_0015F04C` (level),
`D_0015F090` is `D_L00_0015F050`, `D_0015F09C` is `D_L00_0015F05C`, `D_0015F53C` is `D_L00_0015F4FC`, `D_0015F6E8` is
`D_L00_0015F6A8`. The bss block moves by 0x202C0 (`D_00187040` / `D_L00_00166D80`, `D_0018C418` / `D_L00_0016C158`).

### A fold to know about

`func_001EC270` (`Camera_runSetupToNewCam`, calls a type's `activate` hook) and `func_001EC780` (`Camera_Exit`, calls
its `exit` hook) differ only in the hook offset (+0x08 / +0x10), so the overlay catalogue fingerprints them as one
function: `config/overlays/functions.tsv` gives `func_001EC270` two places per level (level 00: 0x1EB848 and
0x1EBD58). The first call in `UpdateAllCamerasLvl` goes to 0x1EBD58, the `exit` wrapper, like the executable's
`Camera_Exit(cur)`. The C says so with the alias `Camera_ExitLvl`; both names are one symbol, and the bytes are the same
either way ([twins](../build/overlays.md#twins-under-one-symbol)).

## 2. Memory map

Executable addresses; the level-00 symbol in the third column. Names are `config/names_local.tsv` rows (suffix `Lvl` =
the level build's copy).

| Address | Level 00 | Name | Type (`structs/camera.h`) | Size | What |
|---|---|---|---|---|---|
| `D_00187040` | `D_L00_00166D80` | `gCamera` / `gCameraLvl` | `CameraSystem` | 0x3A0 | the camera block; transition.c clears 0x3A0 bytes on a level load |
| `D_00187510` | `D_L00_00167250` | `camera_selection_records` / `gCameraSlotsLvl` | `Camera[48]` | 0x1E00 | the camera slots |
| `D_00189310` | (`D_L00_00169050`) | `backup_cam` | `Camera` | 0xA0 | `BackupCurrentCam` copies the current camera here |
| `D_001893B0` | `D_L00_001690F0` | `gCamPostUpdFuncs` / `gCamPostUpdFuncsLvl` | `void (*[16])(void)` | 0x40 | post-update queue (`register_camera_update_callback` caps it at 16) |
| (`D_001894D0`) | `D_L00_00169210` | `active_camera_saved_state_storage` | `u8[0x280]` | 0x280 | state buffer of the current camera (`Camera.state_buf`) |
| `D_00189750` | `D_L00_00169490` | `gCamPrevState` / `gCamPrevStateLvl` | `u8[0x280]` | 0x280 | state buffer of the previous camera |
| `D_001899D0` | | `gCamBackupState` | `u8[0x280]` | 0x280 | state buffer of `backup_cam` |
| `D_00189C50` | `D_L00_00169990` | `camera_selectable_flags` / `level_camera_present_flags` | `s32[48]` | 0xC0 | nonzero = slot in use |
| `D_0018C418` | `D_L00_0016C158` | `debug_menu_state` / `gDebugFreeCamLvl` | `DebugMenu` | | the debug menu with its free camera; `.control` (+0x14, `D_0018C42C`) stops the camera code writing the view |
| `D_001E8F80` | `D_L00_001EAC00` | `camera_types` / `gCameraTypesLvl` | `CameraType[]` | 0x14 each | the camvtbl rows; id -1 ends it |
| `D_0015F08C` | `D_L00_0015F04C` | `cam_post_upd_routine_cnt` / `gCamPostUpdCountLvl` | `s32` | | entries in the queue |
| `D_0015F090` | `D_L00_0015F050` | `gCameraDefs` / `camera_descriptors` | `CameraDef *` | | the level's camera table |
| | `D_L00_0015F054` | `gCameraDefCountLvl` | `s32` | | its rows |
| `D_0015F09C` | `D_L00_0015F05C` | `cam_coll_flag` / `gCamSphereMaskLvl` | `s32` | | collision mask of the camera's sphere probes (`resolve_camera_movement_collisions` passes it to `coll_sphere`) |
| `D_0015F0A0` | `D_L00_0015F060` | `cam_coll_flag_prev` / `gCamSphereMaskBaseLvl` | `s32` | | the same before bit 0x80 |
| `D_0015F098` | `D_L00_0015F058` | `cam_coll_mode` / `camera_collision_mask` | `s32` | | collision mask of the camera's line probes (follow_camera.c) |
| `D_0015F53C` | `D_L00_0015F4FC` | `gFade` / `gFadeLvl` | `f32` | | fade level: 1.0 on a level load, cut by `advance_timed_camera_control` and by cutscenes |

`D_001894D0` (the executable's current-state buffer) and `D_L00_00169050` (the level's backup camera) are not
referenced as symbols; code reaches the first as `gCamPrevState - 0x280` and through `Camera.state_buf`.

Sub-blocks of `gCamera` that code reaches through their own symbols (keep the symbol where the conversion changes
code, section 5):

| Symbol | Level 00 | Field |
|---|---|---|
| `D_00187180` | `D_L00_00166EC0` | `gCamera.pos` (z: `D_L00_00166EC8`) |
| `D_00187198` | `D_L00_00166ED8` | `gCamera.rot.f[2]`, the yaw (lights.c) |
| `D_001871A0` | `D_L00_00166EE0` | `gCamera.shake` |
| `D_001871C0` | `D_L00_00166F00` | `gCamera.current` |
| (`D_001871C4`) | `D_L00_00166F04` | `gCamera.previous` |
| `D_001871D0` | `D_L00_00166F10` | `gCamera.follow` |
| `D_001872B0` | `D_L00_00166FF0` | `gCamera.blend` (`D_001872B2`: `.kind`) |
| `D_00187390` | `D_L00_001670D0` | `gCamera.matrix[0]` (`D_001873A0`: `[1]`, `D_001873B0`: `[2]`) |
| `D_001873D4` | `D_L00_00167114` | `gCamera.underwater` |
| `D_0018C42C` | `D_L00_0016C16C` | `debug_menu_state.control` |

## 3. Layouts

Field names and comments are in `include/structs/camera.h`; this is the overview. Offsets are checked by
`CAMERA_AT`/`CAMERA_SIZE` lines in the header: a wrong one stops the compile.

### Camera (0xA0, one slot)

| Off | Type | Field | Evidence |
|---|---|---|---|
| 0x00 | `VecQuad[3]` | `basis` | rotation rows; `update_camera` copies them to `gCamera.matrix` |
| 0x30 | `Vec4f` | `pos` | position; `UpdateAllCameras` copies x/y/z to `prev_pos` |
| 0x40 | `u8[0x24]` | `type_data` | per-type state the hooks keep |
| 0x64 | `CameraVec3` | `prev_pos` | |
| 0x70 | `void *` | `state_buf` | the type's 0x280-byte state (`gCamCurState` while current, `gCamPrevState` after; gold_bolts_and_teleporters.c reads it as its orbit record) |
| 0x74 | `s32` | `activation` | the rule in `Camera_ActivationCheckPriority`: 0 by priority, 1/2 by priority once `handoff_state` is set, 4 by priority while the hero is in `CameraInfo.clip_volume`, 7 by priority when the hero asks for this id (`Hero.camera_id`), and for id 3 on the rail of `rule7_index`; from `CameraInfo` +0x1F |
| 0x78 | `f32` | `blend_time` | the switch's blend rate (eased) or frames (orbit); <= 0 takes the default; -1 after init |
| 0x7C | `u8` | `priority` | 0 never activates; a higher one takes over; from `CameraInfo` +0x1C |
| 0x7D | `u8` | `handoff_state` | `enum CameraHandoffState`: 0 none, 1 a script posed it, 2 it began from the view of the camera before |
| 0x7E | `s16` | `transition_state` | nonzero: any eligible camera may take over (`release_current_camera` sets 1); the switch reads 2 (blend), 3 and 5 (hand-off), 4 (cut) |
| 0x80, 0x82 | `s16` | `unk_80`, `unk_82` | only set to -1 |
| 0x84 | `s16` | `def_index` | row of `gCameraDefs` |
| 0x86 | `s16` | `id` | from `CameraDef.id`; 0 is the default behind-the-hero camera (`find_camera_record_by_id(0)`, the hero collision moby), 6 turns shake and the underwater test off |
| 0x89 | `u8` | `hit_wall` | `resolve_camera_movement_collisions` hit something |
| 0x8A | `s16` | `snap` | `resolve_camera_movement_collisions` jumps to the target once |
| 0x8C | `s16` | `type` | row of `camera_types` (`find_camera_table_index_by_id(id)`) |
| 0x8E | `s16` | `hard_cut` | 1 when it became current without a blend (the switch's cut and fallback cases, `init_camera_system`); no reader in the camera files |

### CameraType (0x14, one camvtbl row)

`{id, check, activate, update, exit}`. `check(cam, current)` returns a value of `enum CameraCheck`: -1 (never), 1 (always) or anything else (the
activation rule decides); `activate` runs when the camera becomes current; `update` each frame while it is current;
`exit` is what `Camera_Exit` calls, and `UpdateAllCameras` calls it on the current camera first thing each frame.
`tools/overlays.py` names the roles `Init/Activate/Update/ExitCamera_<id>`; `check` is its "init".

### CameraDef (0x20) and CameraInfo

`gCameraDefs[i]`: `id` (+0x0C, u16), `unk_10` (nothing reads it), `info` (+0x1C). `info` points to the camera's parameters: `slot` (+0x04,
set by `setup_level_cameras`), `clip_volume` (+0x0C), `priority` (+0x1C), `blend_kind` (+0x1D: 1 eased blend, 5 orbit
blend, 3 and 6 hand-off), `activation` (+0x1F), `rule7_index` (+0x24).

### CameraSystem (0x3A0, gCamera)

| Off | Field | Type | What |
|---|---|---|---|
| 0x040 | `view_matrix` | `f32[4][4]` | from the level to pixels, with the fog in w (draw.c) |
| 0x140 | `pos` | `Vec4` | eye position |
| 0x150 | `rot` | `Vec4` | Euler angles of `matrix` (`matrix_to_euler`), z the yaw |
| 0x160 | `shake` | `CameraShake[2]` | {amplitude, offset, frames, frames_max}; [0] moves along `matrix[2]`, [1] along `matrix[0]` |
| 0x180 | `current` | `Camera *` | |
| 0x184 | `previous` | `Camera *` | `start_camera_blend` blends from it |
| 0x190 | `follow` | `CameraFollow` | what `update_camera_tracking_state` tracks of the hero (below) |
| 0x270 | `blend` | `CamBlend` | the switch blend (below) |
| 0x350 | `matrix` | `Vec4[3]` | view rotation rows |
| 0x380 | `target_look` | `TargetLook` | the nearest Swingshot target; `setup_level_cameras` clears all but the third |
| 0x394 | `underwater` | `s32` | the eye is under water (draw.c reads it) |
| 0x398 | `frames` | `s32` | frames since the last switch (`update_camera` counts, the switch zeroes) |

`CameraFollow` (+0x190): the hero position with a sprung z (`pos`, `z_vel`), a sprung up vector (`up`, `up_target`,
`up_target_prev`, `up_vel[4]`, minus the hero's `gravity_dir`), last frame's hero position and this frame's movement
split along and across up (`hero_prev`, `hero_delta`, `hero_delta_side`, `hero_delta_up`, `hero_dist`, `side_dist`,
`up_dist`), five frames of hero yaw (`yaw_hist`), the ground-type bits for `cam_coll_mode` (`coll_bits`, +0xC0), the
hero collision moby of camera id 0 (`hero_coll_moby`, +0xC4; always 0, `noop_callback_l` should make it), `fade_rate`
(+0xC8), and the moby the hero stands on with its height change (`ground_moby`, `ground_z`, `ground_dz`).

`CamBlend` (+0x270): `phase` (0 none, 1 start, 2 restart, 3 running), `kind` (the running blend: 0 lerp, otherwise
orbit; 2 orbits around the hero), `next_kind` (what the switch asked for), then two halves:

- `lerp` (+0x10, `CamBlendLerp`): `rot_t`, `rot_rate`, `rot_rate_cfg`, `pos_t`, `pos_rate`, `pos_rate_cfg`,
  `from_rot`, `from_pos`, `pos`, `rot`. `step_camera_blend` eases position and slerps rotation from `from_*` to the
  target camera, advancing `*_t` by `*_rate` times D_0015EE60 (frame scale).
- `orbit` (+0x70, `CamBlendOrbit`): `yaw`, `pitch`, `dist`, `frames_left`, `inv_frames`, `frames`, the axes `fwd` and
  `up`, `rot`, `pos`, `saved_rot`. `step_camera_orbit_blend` steps yaw/pitch/distance toward the target
  and rebuilds the basis.

### Fields that nothing uses

Some fields of the states are only set. This was tested in PCSX2 for the camera behind the hero (21 fields), the camera
of the Swingshot (15) and that of the hoverboard (19): filled with 1000 and with -1 they changed nothing in the view,
while a used field next to them did (tested). Their comments in `include/structs/camera.h` say what the code sets. For the
pose and the orbit camera (0xC0, 0xF0) and `Camera.unk_80` and `unk_82` only the code was read.

## 4. The functions

Executable (`src/game/gameplay/camera.c`), in address order. Callers are from the retail assembly (`jal`); "level"
lists the level copy.

| Address | Name | What | Callers | State |
|---|---|---|---|---|
| 0x1EC038 | `BackupCurrentCam` | copies the current camera and its state buffer to `backup_cam` / `gCamBackupState` | `switch_active_camera_record`, `SwitchCamera`, `init_camera_system` | current, backup |
| 0x1EC098 | `ExecuteCamPostUpdFuncs` | runs and empties the post-update queue | `UpdateAllCameras` (level: `Camera_RunQueuedCallbacks`) | queue |
| 0x1EC120 | `Cam_InterpValues` | damped spring step of one value, clamped | `update_camera_tracking_state` and 16 camera-type functions | |
| 0x1EC210 | `Camera_handleCollWithHero` | would make or delete `follow.hero_coll_moby` by camera id, but what makes it is empty | `UpdateAllCameras`, `UpdateAllCamerasLvl` | follow |
| 0x1EC270 | `Camera_runSetupToNewCam` | calls the type's `activate` | `switch_active_camera_record`, `SwitchCamera`, `init_camera_system` (and the fold, section 1) | types |
| 0x1EC2B8 | `switch_active_camera_record` | picks the blend from the old camera's `transition_state` and the new one's `blend_kind`, installs the new camera | `UpdateAllCameras` (level: `SwitchCamera`) | current, previous, blend, state buffers |
| 0x1EC5B8 | `Camera_ActivationCheckPriority` | whether a camera should take over (type `check`, then the activation rule) | `UpdateAllCameras`, `UpdateAllCamerasLvl` | slots, defs, hero |
| 0x1EC780 | `Camera_Exit` | calls the type's `exit` | `UpdateAllCameras` | types |
| 0x1EC7C8 | `UpdateAllCameras` | `exit` hook, scan of the 48 slots, switch, `update` hook, `prev_pos`, post-update queue | `update_camera` (level: `UpdateAllCamerasLvl`) | slots |
| 0x1EC8D8 | `compute_camera_angles` | yaw, pitch and distance of a point in a frame | the capture functions and `step_camera_orbit_blend` | |
| 0x1ECAB8 | `capture_camera_orientation` | hero moby axes into `blend.orbit` and its angles | `start_camera_blend` (level: `Camera_CaptureHeroRelativeView`) | blend.orbit |
| 0x1ECB98 | `save_camera_vectors` | lerp pos/rot into orbit pos/saved_rot (kind 0 only) | `start_camera_blend`, `Camera_CaptureTransform` | blend |
| 0x1ECC10 | `restore_camera_vectors` | orbit pos/saved_rot back into lerp (kind set only) | the same | blend |
| 0x1ECC48 | `start_camera_blend` | captures the blend source from the previous camera and starts the blend (phase 3) | `update_camera` (level: `Camera_CaptureTransform`) | blend |
| 0x1ECEA0 | `step_camera_blend` | one lerp step; 1 when done | `update_camera_blend` | blend.lerp, pos, matrix |
| 0x1ED080 | `step_camera_orbit_blend` | one orbit step; 1 when done | `update_camera_blend` | blend.orbit, pos, matrix |
| 0x1ED658 | `update_camera_blend` | steps the running blend, ends it | `update_camera`, level frame | blend |
| 0x1ED708 | `apply_camera_shake` | one shake channel into `gCamera.pos` | `update_camera`, level frame | shake, pos |
| 0x1ED818 | `update_camera_tracking_state` | `gCamera.follow` from the hero | `update_camera`, level frame, `init_camera_system` | follow |
| 0x1EDB98 | `update_camera_underwater_flag` | `gCamera.underwater` by a probe through the eye | `update_camera`, level frame | underwater |
| 0x1EDCE8 | `refresh_camera_control_flags` | the probe masks from the hero's state and ground | `update_camera` (level: `Camera_PickCollisionMasksLvl`) | masks, follow.coll_bits |
| 0x1EDE08 | `advance_timed_camera_control` | `gFade -= follow.fade_rate` down to 0 | `update_camera`, level frame | gFade |
| 0x1EDE50 | `update_camera` | the per-frame camera update | `update_resident_gameplay_state` (level: `Camera_UpdateFrame`) | all |

Level copy (`src/overlays/shared/camera_*.c`, level-00 addresses):

| Address | Name | What | Callers |
|---|---|---|---|
| 0x1EB508 | `Camera_RunQueuedCallbacks` | level `ExecuteCamPostUpdFuncs` | `UpdateAllCamerasLvl` |
| 0x1EB578 | `find_camera_record_by_id` | the slot with that `id`, or 0 | `init_camera_system`, camera scripts (the pose camera scripts, `start_orbit_camera`) |
| 0x1EB6A8 | `camera_smooth_angle` | `Cam_InterpValues` for angles (wraps through `FastSubRots`/`FastAddRots`) | 12 camera-type functions |
| 0x1EB7C8 | `release_current_camera` | current camera: `transition_state` 1, `handoff_state` 0 | `pose_camera_end` |
| 0x1EB890 | `SwitchCamera` | level `switch_active_camera_record` | `UpdateAllCamerasLvl`, the pose camera scripts, `start_orbit_camera` |
| 0x1EBDA0 | `UpdateAllCamerasLvl` | level `UpdateAllCameras` | the level frame, `update_debug_camera` |
| 0x1EC090 | `Camera_CaptureHeroRelativeView` | level `capture_camera_orientation` | `Camera_CaptureTransform` |
| 0x1EC220 | `Camera_CaptureTransform` | level `start_camera_blend` | the level frame |
| 0x1ED2C0 | `Camera_PickCollisionMasksLvl` | level `refresh_camera_control_flags` (joined with 0x1ED380/0x1ED3D4) | the level frame |
| 0x1ED428 | `Camera_UpdateFrame` | level `update_camera` (joined with 0x1ED460/0x1ED464) | `load_level_gameplay`, `update_play_frame` |
| 0x1ED5B0 | `find_camera_table_index_by_id` | row of `gCameraTypesLvl` for an id | `setup_level_cameras` |
| 0x1ED600 | `init_camera_system` | camera id 0 becomes current, hard cut, follow reset | `setup_level_cameras`, `place_hero`, `restore_or_clear_level_state`, `first_person_camera_check` ... |
| 0x1ED6D8 | `setup_level_cameras` | the slots from `camera_descriptors`, the block from the hero | `load_level_gameplay` |
| 0x1ED900 | `compute_position_from_spherical_offset` | inverse of `compute_camera_angles` | 5 camera-type functions |
| 0x1ED9B0 | `compute_spherical_offset_from_positions` | yaw, pitch, distance of a vector | 3 camera-type functions |
| 0x1EDA28 | `resolve_camera_movement_collisions` | moves a position toward the target in steps, stopping on `coll_sphere` hits | `update_camera_pose_with_optional_collision`, `update_target_tracking_camera` |
| 0x1FC308 (L02) | `register_camera_update_callback` | adds a function to the post-update queue once (16 at most) | `apply_camera_offset_effect` |

## 5. Rules for editing this code

Each of these was found with the build: breaking it changes bytes.

1. **Same access path.** A local pointer stays a local pointer, a direct global stays direct. `char *c = gCamera;
   *(int *)(c + 0x398)` becomes `CameraSystem *c = &gCamera; c->frames`, not `gCamera.frames`.
2. **A sub-block reached through its own symbol or pointer keeps a pointer to it.** `*(short *)D_001872B0 = 0` written
   as `gCamera.blend.phase = 0` shares `gCamera`'s base register with the rest of `update_camera` (10 bytes differ);
   `CamBlend *b = &gCamera.blend; b->phase = 0;` matches.
3. **Arithmetic that leaves the sub-block stays arithmetic.** `v - 0x20` from a `CameraShake *v` is `&gCamera.pos`,
   but writing that changes which register holds what; keep `(char *)v - 0x20` with a comment naming the field.
4. **Keep the cast of the value, not the address** (conventions.md): `x = (s32)cam->field`, never `*(s32
   *)&cam->field`.
5. **A type of a global changes per file.** Two declarations of one global with different types cannot be in one file.
6. **Existing aliases may stay** when replacing one changes bytes; never add a new one (conventions.md, section 2).
7. Comments: each function's comment says what it does in field names (`gCamera.underwater`, not `D_00187040+0x394`);
   provenance notes ("Adapted from Lombyte (GPL-3.0) ...") stay word for word.

## 6. Known oddities

- The fold of `func_001EC270`/`func_001EC780` in level code (section 1).
- `register_camera_update_callback` is shared code but its symbols are canonical in level 02 (`D_L02_0015F04C`,
  `D_L02_00169670`), so the `Lvl` names above do not cover it.
- Some names of the state mislead: `camera_is_underwater` and `camera_is_underwater_lvl` are both `CameraSystem.underwater`,
  `camera_lighting_reference_angle` is the yaw of the view, `level_previous_camera` is the previous camera, and
  `debug_menu_state` is the debug menu.
- Names from the PAL memory map at 0x15F000 and up describe the running game, which is a level build; the executable's
  own symbol there is a different variable. The game mode is `D_0015F6E8` (`g_game_mode`) in the executable and
  `D_L00_0015F6A8` (`level_game_mode`) in a level. Worth checking for every memory-map name in that range before
  relying on it in executable code.
