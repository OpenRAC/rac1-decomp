# Effects

Particles, explosions, glints, lights, sights, rain and skies of the levels. This is the shared code in
`src/overlays/shared/`, which every level has a copy of. How a frame is drawn is in [render.md](render.md). The
executable has effects of its own in `src/game/render/`, and some files here are the level's version of one there.

| File in `src/overlays/shared/` | What it has | Its twin in `src/game/` |
|---|---|---|
| `particle_create_kill.c` | getting and freeing a particle | `render/partproc.c` |
| `particle_type_registry.c` | the table of the update functions, rain and its splash | `render/partupd.c` |
| `effect_particle_updates.c` | particle types 2 to 43 | |
| `alpha_fade_particle_updates.c` | particle types 44 to 80 | |
| `particle_spawns_and_path_splines.c`, `span_particle.c`, `type_31_particle.c`, `type_49_particle.c` | functions that make a particle and are only in some levels (`type_31` and `type_49` are hexadecimal: types 49 and 73) | |
| `moby_ground_collision.c` | explosions | |
| `glint_effects.c` | drawing a quad and a strip in the level, glints | `render/drawquad.c` |
| `point_lights_and_glows.c` | point lights, the flame and sparks of Oltanis | `render/lights.c` |
| `collision_queries.c` | the queue of the sights (and the collision, see [mobys.md](mobys.md#asking-the-collision)) | `render/effects.c` |
| `radial_particle_burst.c` | the smoke of a shot | |
| `sky_particles.c`, `sky_shells.c` | the skies | `render/skyfunc.c` |
| `span_particle_vu.c`, `strip_emitter_st.c`, `effect_vector_vu.c` | surfaces that flow, have two layers, or reflect | `render/drawquad.c` |
| `geometry_quad_packet.c` | pictures on the screen, for the puzzle of the Trespasser | `render/draw.c` |
| `pulse_waveforms.c` | vibration of the controller; dead, the levels call the one of the executable | `gameplay/actuator.c` |

Colours are words with the red part in the lowest byte: `0xAABBGGRR`. Alpha 128 is full.

## Particles

A particle ([particle.h](../../include/structs/particle.h)) has 64 bytes: 32 that all types share (texture, colour,
size, place, spin, timer) and 32 that its type uses as it wants. There is room for 2048 of them.

- `create_part(type)` gives a particle, or 0 when all are used; `KillPart` frees it.
- The level code also has a copy, `create_part2`, which only flames use (type 12). It has code to give a particle away
  again when all are used, but a jump goes past it. BUG: it writes one part of the new particle three times, so half
  of it is not set to 0.
- `register_part_types` puts an update function for each type in a table. It is called once a frame for each
  particle, and most types free themselves when their timer is over.
- The 81 types and their names are in [part_type.h](../../include/enums/part_type.h). Types 7 and 63 do the same as 5
  and 33, and type 17 does nothing.
- `part_type_textures[type]` is a list of texture ids. Types with a moving picture (fire, splashes) step through it.
- `blend` is `PART_BLENDS` (over what is behind it) or `PART_ADDS` (makes that brighter).
- `size` is in units of 1/210000 (`PART_SIZE_ONE`).

Most types are a picture that faces the camera. Rain, streaks, joint tails, joint rays and beam shots are lines
between two places instead, and for these the width is in the `w` of each place.

What a type does is in the comment above its `update_..._particle`. Some are used all over the game:

| Type | Use |
|---|---|
| `PART_TYPE_SMOKE`, `PART_TYPE_FIRE`, `PART_TYPE_FLAME` | smoke and fire |
| `PART_TYPE_FALLING_SPARK`, `PART_TYPE_DEBRIS` | sparks that fall and bounce, and pieces of an explosion |
| `PART_TYPE_DRIFTING_GLOW` | soft lights: engines (`spawn_engine_flame`), infobots |
| `PART_TYPE_TWEEN` | goes from a colour and size to another |
| `PART_TYPE_GROUND_FIRE` | burning ground; it hits the hero |
| `PART_TYPE_PATH_FIRE` | fire that goes along a path; it hits mobys |
| `PART_TYPE_NUMBER` | a digit, for debugging; `compute_sampled_spline_path_lengths` can show a path with them |

## Explosions

`spawn_explosion` makes everything an explosion needs: a hit for all mobys within a radius, sparks, fire, smoke,
pieces that fall, some glows, a sound, a shake of the camera and a short light. Its arguments say how many or how
large.

- There is less fire when it is near the camera, and sparks, fire and smoke are shorter, and there is no light, when
  the last frame took too long (`simpler`).
- `gold` swaps the red and green of its colours, for the gold weapons.
- The pieces are mobys. The code leaves 10 free places for other mobys; the US and PAL v1.00 versions do not look at
  that.
- `spawn_small_explosion` and `spawn_small_gold_explosion` are fixed versions of it without a hit.

A blast ring on the ground and the light of an explosion are camera blasts (`spawn_flash_light`), which are not part
of these files.

## Glints

A glint is a star of light on something shiny, such as a bolt. There are 16, and `allocate_glint_slot` starts one. It
lasts 24 frames, grows brighter in the first half and darker in the second, and turns by 300 degrees in a second.

## Point lights

A level can have eight point lights on at once. `allocate_packed_color_point_light_slot` takes the colour as a word,
`allocate_float_color_point_light_slot` as three numbers. Both return the number of the light, or -1 when none is free or when
drawing a frame takes more than 0.8 of its time. The caller moves the light and turns it off with
`release_point_light_slot`. A light keeps a list of up to 512 things that it shines on.

## Sights

`queue_sprite` puts a picture in front of everything, at a moby or a place: the sight of a weapon on its target, or
the arrows of the Taunter. It takes three in a frame; more are dropped.

## Rain and snow

Three kinds of drops (`spawn_rain_drop`) and two kinds of other weather (`spawn_weather_particle`, type 73). The
weather itself is in `scoutbot_and_paratrooper.c`.

- They fall with the wind (`particle_drift`), and only over the first 512 by 512 units of the map.
- They look up the height of the ground (`ground_height_at`) when they come over another square of 1 by 1. The long
  drops of rain do not.
- `spawn_rain_splash` finds the exact ground with a line and makes a splash there. Splashes far
  from the camera are clearer. BUG: from 60 units on their
  alpha starts again from 0.

## Skies

A sky ([sky.h](../../include/structs/sky.h)) is a set of shells around the camera, one inside the other. Each level
has a function that draws them, and that turns some by an angle worked out from the frame counter of the level. So
a sky turns 1.2 times slower at 50 Hz. `draw_level_sky` (`src/overlays/l00_veldin1/sky_shells.c`) chooses it.

| Level | Sky |
|---|---|
| Veldin, first visit | two shells, stars, three shells; the fourth shell turns once in 32768 frames |
| Novalis | shells 2, 3 and 4 turn once in 262144, 131072 and 65536 frames |
| Aridia | two shells, stars, two shells; nothing turns |
| Kerwan, Eudora | shell 1 turns once in 65536 frames, shell 2 in 131072 |
| Rilgar | a shell, stars, a shell that turns once in 50000 frames |
| Blarg Station | a shell, stars (also pairs that fade in turns), two shells; nothing turns |
| Umbris | a shell, stars, two shells; the last turns once in 50000 frames |
| Batalia | three shells; the middle one turns once in 40000 frames |
| Gaspar | five shells; shell 3 is tilted and turns once in 25000 frames |
| Orxon | shells 0 to 3 turn once in 65536, 26214, 26214 and 13107 frames |
| Pokitaru, Hoven, Kalebo III | shells 1, 2 and 3 turn as in Novalis |
| Gemlik | two shells, stars, a shell; nothing turns |
| Oltanis | shell 1 turns once in 50000 frames, shell 2 in 100000 |
| Quartu | a shell, stars, a shell; nothing turns |
| Drek's fleet | as Blarg Station, without the pairs |
| Veldin, last visit | seven shells; shell 4 turns once in 40000 frames, shell 5 in 60000 |

A frame is 1/50 of a second in the PAL versions, so 65536 frames are about 22 minutes. There is one more sky
(`SkyShellsEntryUpdate`), for a level 19 that does not exist.

Stars are made when the level starts. Some stand still and twinkle, some go over the sky and blink.

## Surfaces

- `add_uv_scroll_offset` moves a texture along, for water and belts.
- `emit_textured_strip_packet` draws a strip with two layers of texture, such as the liquid of Gaspar.
- `compute_reflection_env_uvs` gives each point the place on a texture where the surroundings would be mirrored.

## Bugs in the original

- `glow_quads_draw` (the blue flame on Oltanis): the corners in its middle start from a wrong value, so the flame
  bends.
- Particles: types 31, 75 and 78 move in ways that were not meant, most of type 28 are gone after one frame, and the gold
  Pyrocitor does not change the colour of its flames, only their pictures.
- `create_part2` leaves half of a new particle as it was.
- `spawn_randomized_bolt_drop`, `SpawnBreakFragment` and `select_auto_aim_target_moby`: see [mobys.md](mobys.md).

The comment `BUG:` marks each one in the code.
