# Orxon's objects

Level 10, Orxon: the level that is played twice. Without the O2 Mask the player is Clank; with it the player is
Ratchet, on another way. The code that only this level has:

- `src/overlays/l10_orxon/platforms_doors_and_bombthrower.c`: who the player is, the Magneboots, doors and buttons, the
  force fields, the Screamer, the darter, the plant that throws bombs.
- `src/overlays/l10_orxon/toxic_crabs_and_gates.c`: the toxic crabs, the Blarg saucers, the gun, the Nanotech
  machine, the gates, the hints.
- `src/overlays/l10_orxon/variants.c`: the sky.

Tags: (seen in game code) is what the matched C does. (measured) was read from the level's own data in the PAL 2.00
files: placed objects, their vars, missions and texts. (assumed) has no proof. Nothing was watched in the running game.

State 0 of an object sets it up once. Times are in [ticks](README.md#words). `command` is the field by which one object
starts another. The kind of the player is `hero.vehicle_mode`; 1 is Clank.

| Class | Object | Update | Placed |
|---|---|---|---|
| 11 | vendor | `vendor_update` | 2 |
| 18 | Magneboots | `magneboots_update` | 1 |
| 22 | who the player is | `player_kind_switch_update` | 1 |
| 351 | place where Gadgebots and Clank come out | `gadgebot_teleport_pad_update` | 5 |
| 353 | gate | `gate_update` | 1 |
| 702 | jet of fire | `fire_jet_update` | 3 |
| 737 | cutscene trigger | `camera_scene_trigger_update` | 1 |
| 750 | Infobot | `infobot_update` | 2 |
| 794 | force field: what hurts | `force_field_update_l10` | 6 |
| 805 | spawn point | `checkpoint_update` | 9 |
| 827 | frog | `frog_update` | 24 |
| 857 | Gadgebot | `GadgebotUpdate` | 31 |
| 915 | Fred | `fred_1_update` | 5 |
| 938 | bomb of the plant | `bomb_938_update` | made by 939 |
| 939 | plant that throws bombs | `bombthrower_grass_update` | 11 |
| 947, 1090 | sparks on a wire | `path_spark_emitter_update`, `path_spark_effect_update` | 2, made by 947 |
| 1015, 1282 | lab door, flame door | `lab_door_update` | 8, 1 |
| 1031 | button in the floor | `button_1031_update` | 4 |
| 1033 | platform that goes up and down | `cycling_platform_update` | 1 |
| 1038 | holder of an energy sphere | `energy_sphere_holder_update` | 9 |
| 1047 | wall that the gun breaks | `gun_target_wall_update` | 1 |
| 1067 | force field: its picture | `force_field_picture_update` | 6 |
| 1068 | Blarg commando | `blarg_space_commando_update` | 5 |
| 1073 | lightning for all force fields | `jitter_strand_grid_update` | 1 |
| 1100 | blocked cave | `blocked_cave_update` | 5 |
| 1117 | platform that sinks | `sinking_platform_update` | 2 |
| 1134 | gold bolt | `gold_bolt_update` | 2 |
| 1141 | lift | `novalis_elevator_update` | 4 |
| 1196 | Screamer | `screamer_update` | 7 |
| 1199 | darter | `darter_update` | 51 |
| 1202 | toxic crab | `toxic_crab_update` | 65 |
| 1229 | Blarg saucer | `BlargShipUpdate` | 5 |
| 1240, 1544 | vent; sparks, drips and smoke | `directional_particle_emitter_update`, `configurable_particle_emitter_update` | 4, 14 |
| 1301 | Bot-Port | `gadgebot_teleport_pad_update` | 5 |
| 1302 | Bot-Device | `bot_door_lock_update` | 5 |
| 1326 | Nanotech machine | `nanotech_upgrade_vendor_update` | 1 |
| 1344 | Helpdesk hints | `help_hints_update_l10` | 1 |
| 1346 | gun | `gun_update` | 1 |
| 1378 | updraft vent | `updraft_vent_update` | 2 |
| 1421, 1424 | gates between the two parts | `gate_1_update`, `gate_2_update` | 1, 2 |
| 1555 | effects of the cutscenes | `infobot_sparks_update_l10` | 1 |
| 1855, 1856 | things that break | `shattering_prop_update_l10`, `breakable_prop_update_l10` | 24, 24 |

Shared scenery not in the table: 28 pterodactyls, 5 ships in the distance, 3 Swingshot targets, 20 places with bolts in
the ground. Crates: 248 with bolts, 17 with Nanotech, 53 of metal, 90 that explode, 15 with ammo.

## The order of the level

The missions of the map (measured), with what makes them done:

| Mission | Player | Done when |
|---|---|---|
| search the laboratories | Clank | the hero has the Magneboots (item 28) |
| cross the wilderness | Clank with Gadgebots | Pokitaru (level 11) can be visited |
| explore | Ratchet | the places of the next two missions on the map were seen |
| catch the Infobot | Ratchet | Hoven (level 12) can be visited |
| buy the Premium Nanotech | Ratchet | bought (row 4 of `gSpecialItems`) |

A hidden mission for Ratchet is the Ultra Nanotech, row 5.

**First visit, as Clank.** The laboratories are doors, buttons and Bot-Devices. At their end are the Magneboots, which
are too small for Clank. Outside, the Gadgebots go through the wilderness with him. The last Bot-Device needs ten of
them and starts the gun; the gun opens the way to the Infobot for Pokitaru.

**Second visit, as Ratchet,** with the O2 Mask. The way goes through the crabs, force fields and saucers to the second
Infobot, for Hoven, and to the Nanotech machine. Gate 1421 then joins the two parts.

## Who the player is (22)

At the start of the level it looks for the O2 Mask (item 6). Without it, the player becomes Clank at one of two cuboids,
which depends on whether the first mission is done, and other music plays. With it, a player who is still Clank becomes
Ratchet at cuboid 27, and the object deletes itself. As long as there is no mask, a text says for up to five
seconds that one is needed.

## The laboratories

**Magneboots (18).** They turn. Within 5 and at their height, cutscene 2 plays, the hero gets item 28 and the game is
saved.

**Lab door (1015) and flame door (1282).** They open upward by 4 in 20 frames. They do not close on the hero, the camera
or a Gadgebot of their group. A door with a number sets row 76 + that number of `gSpecialItems` when it opens; three
doors have one (1 to 3, measured).

What opens them (measured):

| Opened by | Door |
|---|---|
| four buttons (1031): anything that stands on one, Clank or a Gadgebot, holds the door open | three doors; one has two buttons, either is enough |
| Bot-Device (1302) for 3 Gadgebots | the first door |
| Bot-Device for 6 | one door |
| Bot-Device for 6 | two doors at once |
| Bot-Device for 6 | the flame door, in the wilderness |
| Bot-Device for 10 | no door: it starts the gun |

After the mission of a button is done, it counts as pressed for good. A Bot-Device shows how many Gadgebots it still
needs as a number above it, for Clank only.

**Bot-Port (1301).** It moves whoever Clank sends into it, or Clank within 0.5, to its pad of class 351. Gadgebots
cannot climb, so there is one beside each ledge.

**Sparks (947) and fire (702).** The sparks run along a wire at speed 5 and start again two seconds after the end;
they hurt within 0.15. The jets burn for two seconds and rest for three.

## Force fields (794, 1038, 1067, 1073)

A field stays on while one of its energy spheres is left. The six fields have one to three spheres each
(measured). When the last is destroyed, the field fades in half a second. It takes one health from the hero who touches
it. The fields are not there for Clank.

To draw them, one object (1073) makes the lightning for all: strands of 20 points that start straight and drift apart
for 45 frames. The picture (1067) draws strips of it, one above the other.

## Enemies

**Toxic crab (1202).** Health 5; a hit during an attack with the Walloper takes at most 2. It sleeps until its group wakes: from a
hit, a Screamer, the end of an energy sphere, or the hero who touches it. The hint says that tiptoe does not wake
them. It follows the hero, a Decoy or a chicken of the Morph-o-Ray up to 30 from its home, and the crabs of a group come from different
sides. It has one claw attack that takes one health. After five seconds without a target it goes home and sleeps,
unless the player is Clank. Hits through a wall do not count, and a crab cannot hurt another one. The states
are in `enum ToxicCrabState`.

A crab that a Taunter called in the last three or four seconds and that touches a force field gives skill point 17, "Hey, Over Here!".

**Screamer (1196).** Health 1. It rises when the hero is near and flies along a path. At marked points it screams, and
the crabs of one group wake up. It does not attack. A kill while the hero stands in cuboid 71 gives skill point 16,
"Sniper".

**Darter (1199).** Health 1, in swarms of a group. When one attacks, the others may not for the next 5 frames, so they
come one after the other. There are two sorts: one flies about near its home and dives at the hero, the other flies up
to 1.5 below the middle of a cuboid, and comes to a hero in the cuboid at the height of the middle.

**Blarg saucer (1229).** Health 9. It is hidden until its target enters a cuboid, flies in on one path and then along
a second one, at whose end it stays. It fires rockets for 5 seconds from two barrels in turn and pauses for 3.5. It aims ahead of
Clank. It fires only when the last collision test hit its target: at Ratchet nothing may be in between,
for Clank the code always says yes. It flies off when the hero gets to the end of its area. A player without a
Devastator gets a hint.

**Plant (939).** One bomb every 4 to 10 seconds. A bomb bounces until it lies still, turns red for four seconds and
explodes, 1.5 wide. A hit sends it away, and then it explodes where it lands.

## The gun (1346)

The Bot-Device for ten Gadgebots sets it to state 2. It turns to three targets one after the other and shoots each:
two saucers and a wall (1047) (measured). Its first turn starts the cutscene of its trigger (737). Then it opens gate
353, which slides 3.75 aside at 1 per second, and behind it is the Infobot. Done once, it stays done: on later visits
the targets are gone.

## Blocked caves (1100)

Only a missile of the Visibomb, or of the gold Devastator, that comes from the side of its -x axis opens one, for good. Five are
placed.

## Gates between the two parts (1421, 1424)

Both are always open for Clank. For Ratchet, 1421 swings open by 80 degrees in one and a half seconds when they enter
cuboid 30, or when Hoven is known. The sliding doors 1424 open when Hoven is known, and until then the lift behind
them does not run. So Ratchet can go back a short way after the Infobot.

## Nanotech machine (1326)

Triangle, within 4 and in front of it, buys first the Premium Nanotech (4000 bolts, 5 health), then the Ultra Nanotech
(30000 bolts, 8 health). Each plays a scene and saves the game. The test is "more bolts than the price", so a hero with
exactly 4000 is refused.

## Helpdesk hints (1344)

| Message | When |
|---|---|
| tiptoe past sleeping enemies | in cuboid 35 |
| Premium and Ultra Nanotech | in cuboid 36 |
| the Magneboots are too small | Clank has them |
| Bot-Ports | with a Gadgebot, within 15 of both the first port and its pad |
| Bot-Devices | with a Gadgebot, in cuboid 54 while the first door is shut; not at the first time, only 8 to 18 seconds (7 to 22 at 50 Hz) after they were last there |
| the Devastator against saucers | a saucer comes, or the hero is in the cuboid for it, and has none |

The texts have names in `include/enums/text_id.h` (`HELP_TIPTOE` and so on).

## Platforms

One (1033) goes up 1.5 in 45 frames, waits two seconds, goes down and waits again. Two (1117) float and sink for as
long as the hero stands on them.

## Oddities

- The Nanotech machine refuses a hero with exactly the price.
- On a later visit the done gun deletes its first target twice in the first frame, and never looks at the third one.
- When a shut sliding door (1424) finds that it was opened before, or that the player is Clank now, it counts as open
  but stays at its shut place.
- A drip lives as long as a fall from the height of the ground there, not from the drip to the ground (assumed).
- A bomb that the hero kicked back belongs to nobody, so its hit has no source.
- The second explosion of the wall that a missile breaks is not at the wall.
- The first sparks of a telepot pad take their speed from a vector that nothing cleared.
- When a darter attacks in its second way, the kind, strength and source of its hit are left unset.
- One test of the Screamer has 0 where the same test of the darter has 1, so only half of its cuboid counts.
