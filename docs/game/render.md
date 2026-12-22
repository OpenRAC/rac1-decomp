# Rendering

How a frame is drawn. The code is in `src/game/render/`; a level has its own copy of it, with more kinds of effects.

The parts that loop over many objects are assembly from the original, for the VU0, the scratchpad and the VU1. The
comments in their files say what goes in and what comes out.

| File | What it holds |
|---|---|
| `draw.c` | the frame, the view, fog, what can be seen, the memory of the GS, fonts, rectangles on the screen |
| `vuchain.c` | the packet of a frame, and the waiting for its parts |
| `framebuf.c` | the pictures in the memory of the GS |
| `tfragfunc.c`, `tfragproc.c` | the ground (tfrags) |
| `tiefunc.c`, `tieproc.c` | large objects that never move (ties) |
| `shrubfunc.c`, `shrubproc.c` | small ones (shrubs) |
| `mobyproc.c`, `cmecpu.c` | mobys: lists, poses, packets, skin and light; the C is in `src/game/moby/` |
| `skyfunc.c`, `skyproc.c` | the sky |
| `shadowproc.c` | shadows |
| `partproc.c`, `partupd.c` | particles |
| `effects.c`, `lights.c`, `drawquad.c` | lens flares and local fog; lights; quads in the level |
| `collproc.c`, `miscproc.c` | not drawing: collision with the level; DMA and unpacking |

A file with `proc` in its name is assembly, and the one with `func` is the C around it.

## The packet

Everything that is drawn in a frame goes into one long list of DMA tags, the packet. `g_render_packet_cursor` is where
the next part goes. There are two packets: one is sent while the CPU writes the other, so the picture is one frame
late.

- `VU1_sendChain` ends the packet and sends it, and `VU1_swapChain` takes the other one. When it is too large, nothing
  is sent at all.
- `VU1_addGSregister`, `VU1_addDataRef`, `write_vif_unpack_packet`, `VU1_setScissor` add small things to it.
- `append_dma_tag(CHAIN_PART_DONE(part))` marks the end of a part. The DMA interrupts there, and `VU1_syncChain(mask)`
  waits for it. If that takes too long, the GS is started again.

## A frame

`draw_whole_frame` draws all of it. The calls with labels between the steps are for a profiler, and they do nothing here. What is drawn follows two sets of switches: `draw_enable_mask_f`, and
`draw_config` for the debug menu. A level has its own copy of the function, with a mask of its own,
`level_draw_enable_mask`.

1. `update_camera_view_matrices`, then `UpdateOcclusion`: what can be seen from here.
2. The sky (the picture is cleared only when there is none).
3. The ground, the ties, effects list 2, the shrubs.
4. The textured pieces that fade out far away (`draw_level_fading_pieces`; they are not texts), effects list 3, the mobys.
5. Effects list 1, lens flares, spots of light, particles, effects list 4, glowing pictures, pictures at mobys.
6. A blur (`AA_BlurPass`), when it is on.
7. The HUD, the help window, the black bars, the subtitles.
8. Colours over the screen: under water, fade to black, fade to white, screen effects.

Then the CPU waits for part after part of the packet that is being drawn. As soon as the ground is drawn it works out
the light on the ground for the next frame, then the same for ties, shrubs and mobys. It must wait, as the VU1 still
reads the old values.

Code that wants to draw something calls `AddDrawCallback(fn, arg)` or one of its three sisters, one for each list. The
lists are empty again after each frame.

### Textures

The memory of the GS is too small for all textures, so each part of a frame loads its own. Which ones it needs is
known only after its objects are worked out, but the GS needs them first. So the packet jumps:

1. The part leaves room for one DMA tag and writes what it draws.
2. Behind that it writes the upload of the textures (`DmaTieTextures` and the like).
3. The tag at the start now jumps to the upload, and the upload jumps back.

`Patch...Gifs` then puts the place of each texture in the registers that the models set. `SetupGifPaging` and
`DoGifPaging` do the same for effects and the HUD, and `SetupSkyGifPaging` and `DoSkyGifPaging` for the sky.

At 50 Hz `DrawTies_2` draws the ties in two halves, first the classes with an even number, so that each half has the
whole memory for its textures. At 60 Hz `DrawTies_1` draws them at once.

### Two pictures

The large picture is the one drawn. The small one is what the TV shows, and is made from the large one, which smooths
the edges. `PutDrawBufferLarge` and `PutDrawBufferSmall` choose. `setup_render_target` draws into a texture instead.

## What can be seen

A level has a grid with a list of 1024 bits for each cell: which pieces of the level can be seen from there.
`BuildOcclVisibility` finds the cell of the camera. When it has no data, it takes the cells around it, the last good
list, everything, or what the level gives for that side (`occl_fallback_mode`). An object that is not in the list is
not drawn, and one that is still has to be in the picture.

## Light and fog

- Two lights from far away light all objects. One can turn with the camera.
- Up to eight point lights. Each keeps a list of the ground, ties and shrubs that its sphere touches, and looks again
  when it has moved more than 8 units. An object takes at most four of them.
- The level has one fog, and another one for under water, where things also end sooner (`UpdateFog`). Some areas have
  their own (`update_camera_environment_from_regions`).

## Sky

Shells around the camera, one in the other, some with textures and some with only colours. Three functions in
`skyfunc.c` turn them in different ways, and the levels have more. The two buffers in the scratchpad take turns: one
is filled while the other is drawn.

## Particles

What the level code makes with them (smoke, explosions, rain) and the skies of the levels: [effects.md](effects.md).

`create_part(type)` gives a particle, or NULL when there is no room. `UpdateParts` moves all of them, and `PartProc`
draws them. Each type has its own data in `Particle.data`. The function that fills it is `PartType..Spawn`: one is in
`partupd.c`, the others are level code.

## Text

Three fonts: small, normal and large, with a function for each (`FontPrintSmall`, `FontPrintCenter`,
`font_print_right_large`, and so on). `FontPrintWindow` puts a text in a box with as many lines as it needs. Bytes 8
to 15 in a text change the colour, and the other ones below 32 are the buttons of the controller.
