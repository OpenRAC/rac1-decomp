/* Quartu's (level 15) own copy of a function of the hero. The other levels' version is in hero_idle_and_animation.c. */
#include "common.h"
#include "include_asm.h"
#include "structs/hero.h"
#include "structs/item_def.h"
#include "enums/hero_anim.h"
#include "overlays/shared/hero_animation_slots.h"
extern Hero g_hero;
extern ItemDef quartu_item_defs[];

/* hero_idle_sequence: which animation the hero stands with: that of the item in use, if WITH_ITEM is set. Quartu
   asks for Giant Clank here, who lives in this level. */
int l15_hero_idle_sequence(int with_item) {
#define HERO_LEVEL 15
#include "overlays/shared/hero_features.h"
#define item_defs quartu_item_defs
#include "overlays/shared/hero_idle_sequence.inc"
#undef item_defs
#undef HERO_LEVEL
}
