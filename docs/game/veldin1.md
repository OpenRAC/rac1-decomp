# Veldin's objects (first visit)

Level 0, Kyzil Plateau on Veldin: the start of the game. The later visit is another level, 18. The code that only this
level has is small:

- `src/overlays/l00_veldin1/vendor_orb_and_robots.c`: Clank, the hints, the robots, the effects of the cutscenes.
- `src/overlays/l00_veldin1/sky_shells.c` and `sky_particles.c`: the sky, and what a level adds to its cutscenes.

Tags: (seen in game code) is what the matched C does. (measured) was read from the level's own data in the PAL 2.00
files: placed objects, their vars, missions and texts. (assumed) has no proof. Nothing was watched in the running game.

State 0 of an object sets it up once. Times are in [ticks](README.md#words). Cuboids are boxes that the level places;
objects name them by number.

| Class | Object | Update | Placed |
|---|---|---|---|
| 13 | bolt | `bolt_update` | 29 |
| 500, 501, 511 | crates: bolts, Nanotech, ammo | `crate_update` | 103, 2, 6 |
| 530 | ship | `veldin_ship_update` | 1 |
| 749 | horny toad | `horny_toad_update` | 16 |
| 760 | smoking fire | `particle_spawner_smoke_fire_update` | 6 |
| 809 | what all the fires share | `smoke_fire_controller_update` | 1 |
| 834 | Clank | `clank_cutscene_trigger_update` | 1 |
| 1060 | red orb | `red_orb_update` | 21 |
| 1413 | Helpdesk hints | `help_hints_update_l00` | 1 |
| 1440 | robot | `veldin_robot_enemy_update` | 9 |
| 1471 | the beams of the robots | `beam_slot_controller_update` | 1 |
| 1545 | effects of the cutscenes | `phase_effect_controller_update` | 1 |
| 1564 | pterodactyl | `pterodactyl_update` | 25 |
| 1781, 1782 | red plant, green plant | `red_plant_update` | 33, 36 |

There is no vendor (measured).

## The order of the level

The map has one mission: to find where the ship crashed. It is known from the start and done when Kerwan (level 3) can
be visited (measured), so not on this level.

1. The hero starts at their ship. The hints come one after the other along the plateau.
2. They pass nine robots. No door and no counter depends on them: the level can be done without a fight (nothing in the
   code waits for the robots).
3. Clank waits beside the crashed ship. The talk with him ends the level: the hero flies to Novalis (level 1).

## Clank (834)

- During a cutscene the object is hidden, because the scene brings its own Clank.
- On the first visit the talk starts from up to 510 away (twice `DialogState.range`). `gSpecialItems[SPECIAL_ITEM_MET_CLANK_ON_VELDIN]`
  is set as soon as the level starts, before any talk. From then
  on the hero must be within 6 of him, or within 32 while inside his cuboid.
- After step 4 of the talk he asks for the flight with `request_space_load(1)`.

## Helpdesk hints (1413)

The object asks for a message again and again until `help_records` says that it was played.

| Message | When |
|---|---|
| welcome | at once |
| how to stop a message | in cuboid 11 |
| Comet-Strike | in cuboid 0, if the player has not done one yet |
| Hyper-Strike | in cuboid 1, if the player has not done one yet |
| Bomb Glove | in cuboid 2 |
| Nanotech | when one of the two Nanotech crates is gone; one text for less than 4 health, another otherwise |

`usage_stats` tells whether the player did a move before.

## Robot (1440)

Health 2. It turns to its target at 720 degrees per second and turns a beam away from it.

- **Way in**: eight of the nine have a path (measured). They wait until the target is in their area and then walk it at
  12 per second. The ninth stands from the start.
- **Target**: the hero, a Decoy, or a chicken that the Morph-o-Ray made, within 24. For three to five seconds after
  a Taunter called it the reach is 37. The ninth robot has a horny toad in its vars and shoots at that while it is
  nearer than the hero (measured): a small scene for the player to see (assumed).
- **Beam**: 5 long, one point of damage. It starts at about the target and turns to 8.6 degrees beside it. Only
  three robots can shoot at once, since there are three slots; a robot renews its slot every frame, and a slot that was
  not renewed is free again.
- After a hit, or when its animation has looped a few times, it lets the slot go and turns to the target again.
- A hit throws it back. At its death it explodes and leaves pieces (classes 1963 and 1933 to 1935).

States: 0 set-up, 1 waits for its path, 2 follows the path, 3 turns to the target, 4 starts the beam, 5 sweeps,
6 returns, 7 was hit, 8 dies.

The vars are `VeldinRobotVars`, the states `enum VeldinRobotState` in `vendor_orb_and_robots.c`.

- Three of the four particles of its flame are set to follow a place in the vars of another robot, the Sentrybot. Here
  that place holds the rotation of the target, which is outside of the map, so they are gone at their first update.

## Effects of the cutscenes (1545)

Scene 2: sparks around the Infobot after 1560 frames. Scene 3: the same sparks all the time. Scene 4: a trail of fire
and smoke behind an actor from frame 150 to 220.

## Sky

`draw_level_sky` is in every level and calls the function of its own level. For Veldin that draws two shells, the
particles, and three more shells; the fourth turns once in 32768 frames, about nine minutes at 60 Hz and eleven at 50.

`apply_level_specific_cutscene_moby_effects`, in the same file, adds effects to the actors of a cutscene, by level:
mirror shine for the ships of Veldin and Umbris, smoke on Kerwan, sparks on Oltanis, zone light on Quartu.
