# Private data of mobys (pvars)

Each kind of moby keeps data of its own: a timer, a path, the moby it hunts. `Moby.pvars` points to it, and the update
function of the class casts the pointer to the struct of that class. This page says where those structs are, what many of
them have in common, and which layouts come from Wrench. What a moby is: [mobys.md](mobys.md).

## Where the structs are

- A struct that one file uses is in that file, near the update function, and is mostly called `<Name>Vars`.
- One that several files use is in `include/pvars/`, by level (`novalis.h`) or by object (`rocket.h`).
- [`include/pvars/moby_pvars.h`](../../include/pvars/moby_pvars.h) has the layouts of Wrench. No source file
  includes it. Where it differs from the struct in the C, the C is right.

To find the struct of class N, look for its update function ([how](architecture.md#the-dispatch-tables-which-function-updates-moby-class-n)).
Its first lines cast the pvars:

```c
void novalis_elevator_update(Moby *moby) {
    ElevatorVars *vars = (ElevatorVars *)moby->pvars;
```

## How much room they have

A moby that code makes with `CreateMoby` has 0x80 bytes, which start as zeros. A moby that is placed in the level has
what its class needs: the level file holds the first values, and the loader makes a copy for each moby
([system.md](system.md#loading-a-level)). That is why a level can give two mobys of one class different paths or times.

## What many classes have in common

### Talks

The people who talk to the hero (the plumber, Skid McMarx, Big Al, Edwina and others) have the same struct for it,
`DialogState` in `include/structs/dialog.h`. It is `npcVars` in Wrench. Its list of steps (`DialogStep`, `npcStep` in
Wrench) says for each step:

- the text and the scene (-1 for none);
- what the hero must have (`need`, `need_item`): bolts, an item, a gold bolt;
- the step after it, and the ones to go to when the hero has it or has it not.

`DialogState` also has the range in which the hero can talk to them, and `starts_itself` for one who talks without the
Triangle button. The texts are numbers of help texts of the level, not strings.

### Joints that turn

`JointTurn` (`include/structs/joint_turn.h`, 0x80 bytes) turns one joint softly, such as a head that looks at the hero.
It begins with a `Manip` (`include/structs/manipulator.h`, 0x40 bytes), which changes a joint after the animation. They
are `Tweaker` and `Manipulator` in Wrench. See [Joints and animations](mobys.md#joints-and-animations).

## The classes in Wrench's header

The level is the one whose program has the update function (`config/overlays/names.tsv`). The sizes and the names of the
fields are Wrench's; the code of this repository has not been compared with each of them.

| Class | Name | Levels | Struct in the C | Struct of Wrench | Size | What it is |
|---|---|---|---|---|---:|---|
| **90** | Bob | Pokitaru (11) | `BobVars` | `PVar_Moby90_Bob` | `0x190` | Robo-Trainer NPC (embeds `npcVars`) |
| **114** | Resort Owner | Pokitaru (11) | `ResortOwnerVars` | `PVar_Moby114_ResortOwner` | `0x2E0` | NPC (`npcVars`, dialogue chains) |
| **282** | Miner | Hoven (12) | `MinerVars` | `PVar_Moby282_Miner` | — | NPC with the Raritanium |
| **298** | Fred | Pokitaru (11) | `FredVars` | `PVar_Moby298_Fred` | `0x190` | NPC (`npcVars`) |
| **328** | Edwina | Hoven (12) | `EdwinaVars` | `PVar_Moby328_Edwina` | `0x190` | sells the Hydro-Pack (`SubVars`, `npcVars`) |
| **613** | Water Current | Novalis (1) | `WaterCurrentVars` | `PVar_Moby613_WaterCurrent` | `0x30` | water that carries the hero (`pathlink flowPath`, `float speed`) |
| **726** | Novalis Lift | Novalis (1), Kerwan (3), Gemlik (13) | `ElevatorVars` | `PVar_Moby726_NovalisLift` | `0xD0` | lift (`SubVars`, `movePath`; what Wrench calls `moveSpeed` is the travel time in seconds) |
| **750** | Infobot | all but 2, 9, 11, 16, 18 | `InfobotVars` | `PVar_Moby750_Infobot` | `0xD0` | Infobot (`int levelId`, the planet that it opens) |
| **774** | Plumber | Novalis (1), Batalia (8) | `PlumberVars` | `PVar_Moby774_Plumber` | `0x1A0` | NPC (`npcVars`, `mobylink infobot`) |
| **786** | Skid's Agent | Aridia (2) | `SkidsAgentVars` | `PVar_Moby786_SkidsAgent` | `0x190` | NPC (`npcVars`) |
| **788** | Skid McMarx | Aridia (2) | `SkidVars` | `PVar_Moby788_SkidMcMarx` | `0x1B0` | NPC (`npcVars`, gives the hoverboard) |
| **851** | Qwark (Oltanis) | Oltanis (14) | `QwarkOltanisVars` | `PVar_Moby851_QwarkOltanis` | `0x1A0` | Captain Qwark as an NPC (`npcVars`) |
| **909** | Big Al | Kerwan (3) | `BigAlVars` | `PVar_Moby909_BigAl` | `0x1A0` | NPC, Heli-Pack (`npcVars`) |
| **914** | Robot Qwark | Kerwan (3) | `RobotQwarkVars` | `PVar_Moby914_RobotQwark` | `0x50` | the Qwark at the training course (`npcVars`) |
| **918** | Hoverboard Girl | Rilgar (5) | `HoverboardGirlVars` | `PVar_Moby918_HoverboardGirl` | `0x280` | starts the race (`npcVars`, `Tweaker tweaks[4]`) |
| **924** | Sam | Oltanis (14) | `SamVars` | `PVar_Moby924_Sam` | `0x1A0` | the scrap merchant (`npcVars`) |
| **1111** | Ocean Surface | Pokitaru (11), Kalebo III (16) | `OceanVars` | `PVar_Moby1111_PokitaruOcean` | `0x30` | water surface (`float surfaceZ`) |
| **1135** | Teleporter | 1, 7, 8, 12, 13, 16, 17, 18 | `TeleporterVars` | `PVar_Moby1135_Teleporter` | `0x50` | teleporter pad (`mobylink destination`) |
| **1455** | Gadgetron CEO | Kalebo III (16) | `CeoVars` | `PVar_Moby1455_GadgetronCEO` | `0x200` | NPC (`SubVars`, `npcVars`) |

## Why the layout matters

The type of a field decides the instruction: `lwc1` and `swc1` for `float`, `lh` and `lhu` for `s16` and `u16`, `lb` and
`lbu` for `s8` and `u8`. So a field with the wrong type or place gives other bytes, and in a port a wrong value.

To give a raw offset a name, add the field to the struct of the class, use it, and
[check the file](conventions.md#6-verifying-a-change). `tools/extract/moby_classes.tsv` has names for the classes.

## Sources and Attribution

The structures in this document and [`include/pvars/moby_pvars.h`](../../include/pvars/moby_pvars.h)
are adapted from **[Wrench](https://github.com/chaoticgd/wrench)** by
**chaoticgd and contributors**, licensed under the **GNU General Public
License v3.0 or later (GPL-3.0-or-later)**.

Specific upstream files:
- `data/overlay/src/game_common/links.h`: link identifier types
- `data/overlay/src/game_common/npc.h`: NPC state machine (`npcVars`, `npcStep`, `npcstring`)
- `data/overlay/src/game_common/mobyfunc.h`: IK `Manipulator`
- `data/overlay/src/game_common/mobyutil.h`: head-tracking `Tweaker`
- `data/overlay/src/game_rac/mobyutil.h`: R&C 1 common moby sub-vars
- `data/overlay/src/game_rac/update/moby*.h`: level-specific moby update structs

See [`THIRD_PARTY_NOTICES.md`](../../THIRD_PARTY_NOTICES.md) for full licensing terms.
