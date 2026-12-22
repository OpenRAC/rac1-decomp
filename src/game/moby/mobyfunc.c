/* The mobys of the levels and of the executable: making and deleting them, the frame of their animation, the sound that
   goes with it, the manipulators of their joints, and the drawing of the list of mobys.
   mobyfunc.cpp in the original source; text 0x20D348-0x20E6B8. Name and boundary from the NTSC split of this game,
   mapped to PAL by matching function sizes -- see docs/history/decomp-progress.md. */

#include "common.h"
#include "structs/moby.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "game/render/draw.h"
#include "game/render/vuchain.h"
#include "data/executable.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"
#include "game/audio/sound.h"
#include "game/system/stub.h"
#include "game/ui/pause.h"
#include "structs/draw.h"
#include "structs/gs.h"
#include "structs/gs_packet.h"
#include "structs/manipulator.h"
#include "structs/voice.h"

extern char voice_pool[]; /* SoundVoices */

/* The mobys that the code makes are between these two; the ones of the level are before them. */
extern Moby *moby_instance_end MACRO_ADDR;
extern Moby *moby_instance_perm_end MACRO_ADDR;
extern u8 *g_moby_vars MACRO_ADDR; /* MOBY_VARS_SIZE bytes for each of them */

#define MOBY_VARS_SIZE 128
#define MOBY_GONE_FOR_GOOD 253 /* Moby.state */
#define MOBY_FREE 254
#define NO_GRID_BOUNDS 0x80807F7F /* the bytes of Moby.grid_bounds of a new moby: in no cell */
#define MOBY_SHADOW_RANGE 24
extern int world_update_time MACRO_ADDR;
extern int num_spawnable_mobys MACRO_ADDR;
extern char s_tried_to_create_moby[];
extern void InitMobyInstance(void *, int);

/* Makes a moby of a class in the first free place, and returns it with its pvars cleared, or 0 when all places are
   taken. A place can be used again only two frames after its moby was deleted. */
Moby *CreateMoby(int oClass) {
    Moby *m;

    for (m = moby_instance_end; m < moby_instance_perm_end; m++) {
        if (m->state >= MOBY_FREE && (unsigned int)world_update_time >= m->free_until) {
            if (m->state == MOBY_LIST_END) {
                m[1].state = MOBY_LIST_END;
            }
            InitMobyInstance(m, oClass);
            m->pvars = g_moby_vars + (m - moby_instance_end) * MOBY_VARS_SIZE;
            FastMemSet((char *)m->pvars, 0, MOBY_VARS_SIZE);
            if (num_spawnable_mobys != 0) {
                num_spawnable_mobys--;
            }
            return m;
        }
    }
    STUB_printf(s_tried_to_create_moby, world_update_time, oClass);
    return 0;
}

extern unsigned char resident_class_slot_by_id[] NOT_SDA;

extern MobyClass *moby_class_resources[];
extern Moby *moby_instances MACRO_ADDR;
extern void update_moby_animation_state(Moby *);

/* Clears a moby and makes it one of a class: the light and the bounds that all mobys start with, and what its class
   says. A class without an update function is not in the list of the mobys to update, unless its first animation has
   more than one frame. A moby of an unknown class is not drawn.
   KEPT: the order of the stores. */
void InitMobyInstance(void *moby, int oClass) {
    Moby *m = (Moby *)moby;
    unsigned char slot;
    int index;
    MobyClass *class;

    FastMemSet(m, 0, sizeof(Moby));
    slot = resident_class_slot_by_id[oClass];
    m->alpha = 128;
    m->class_slot = slot;
    m->hit_slot = MOBY_NO_HIT;
    m->group = 255;
    m->bounds_frame = 255;
    m->lod_dist = 255;
    m->oclass = oClass;
    m->light = 0x40404000000000L;
    m->occlusion = 0x7F80;
    index = ((char *)m - (char *)moby_instances) >> 8;
    m->pose_key = index << 16;
    m->index = index;
    m->anim_trigger_count = 0;
    m->loop_sound = 255;
    m->grid_bounds[0] = 127;
    m->grid_bounds[2] = 128;
    m->sound_slot = 255;
    m->grid_bounds[1] = 127;
    m->grid_bounds[3] = 128;
    m->update = (void (*)(Moby *))moby_class_updates[m->class_slot];
    if (m->update == 0) {
        m->flags |= MOBY_NO_UPDATE;
    }
    class = moby_class_resources[m->class_slot];
    if (class != 0) {
        MobyClass *c;

        m->pclass = class;
        m->lod_dist = class->lod_dist;
        m->flags |= class->flags;
        m->collision = class->collision;
        m->scale = class->scale;
        m->anim_speed = 1.0f;
        m->blend_rate = 1.0f;
        if (class->glow_color != 0) {
            m->flags |= MOBY_GLOWS;
            m->glow_color = class->glow_color;
        }
        if (m->pclass->has_shadow != 0) {
            m->shadow_range = MOBY_SHADOW_RANGE;
            m->flags |= MOBY_HAS_SHADOW;
            *(int *)&m->height_min = 0;
            *(int *)&m->height_max = 0;
            m->shadow_light = 0;
        }
        if (m->pclass->metal_part_count != 0) {
            m->metal_dist = 24;
        }
        if (m->pclass->seqs[0] == 0) {
            return;
        }
        update_moby_animation_state(m);
        if (m->pclass->seqs[0]->nframes >= 2) {
            m->flags &= 0xFFFF & ~MOBY_NO_UPDATE;
        }
        /* One sequence of one frame: it stands still. */
        c = m->pclass;
        if (c->seq_count == 1) {
            if (c->seqs[0]->nframes < 2) {
                m->anim_speed = 0.0f;
                if ((s8)c->seqs[0]->loop_sound < 0) {
                    m->flags |= MOBY_NO_ANIM;
                }
            }
        }
        return;
    }
    m->pclass = 0;
    m->flags |= MOBY_NO_BOUNDS | MOBY_HIDDEN;
    m->collision = 0;
}

/* Takes a moby away: one of the level's own is gone for good (253), and the place of one that the code made is free
   (254) from two frames later on. */
void DeleteMoby(Moby *m) {
    if (m < moby_instance_end) {
        m->state = MOBY_GONE_FOR_GOOD;
    } else {
        m->state = MOBY_FREE;
    }
    m->free_until = (long)(world_update_time + 2);
    update_moby_grids(m, NO_GRID_BOUNDS);
}

#define MOBY_POSE_KEPT 255 /* Moby.seq: the pose is row Moby.frame of the kept ones */
#define NO_SOUND 255 /* Moby.loop_sound and sound_slot */

/* Finds the data of the two frames a moby is between, and the sound and the triggers of its sequence. A kept pose
   (MOBY_POSE_KEPT) is in debug_font_buffer, 2048 bytes each.
   KEPT: the sequences through `class`, as an array in it. */
void update_moby_animation_state(Moby *m) {
    MobyClass *class;
    if (m->seq != MOBY_POSE_KEPT) {
        class = m->pclass;
        m->cur_frame_data = class->seqs[m->seq]->frames[m->frame];
        m->anim_trigger_count = class->seqs[m->seq]->trigger_count;
        m->loop_sound = class->seqs[m->seq]->loop_sound;
    } else {
        m->loop_sound = m->seq;
        m->anim_trigger_count = 0;
        m->cur_frame_data = (void *)((int)&debug_font_buffer[m->frame << 11]);
    }
    m->next_frame_data = m->pclass->seqs[m->next_seq]->frames[m->next_frame];
}

/* Plays the sound that goes with the sequence of a moby: stops the old one when the sequence wants another, and starts
   the new one at a later call: advance_moby_animation asks for that every fourth frame. */
void update_moby_voice(Moby *m) {
    if (m->sound_slot != NO_SOUND) {
        int slot = m->sound_slot;
        VoicePoolRow *voice = (VoicePoolRow *)(voice_pool + slot * sizeof(SoundVoice));
        if (voice->owner != m) {
            m->sound_slot = NO_SOUND;
        } else if (voice->linked_index != m->loop_sound) {
            release_voice_slot(slot);
            m->sound_slot = NO_SOUND;
        }
    } else if (m->loop_sound != NO_SOUND) {
        m->sound_slot = Moby_PlaySound(m->loop_sound, VOICE_LOOPS, (int)m);
    }
}

LINKER_REMNANT("asm/remnants/text", func_0020D828);

/* The frame of its animation that a moby shows, with the part after the point: between the two frames it is blended
   from, unless the second is in another sequence or before the first (the sequence starts again). */
float get_moby_anim_frame(Moby *m) {
    AnimFrame *frame;

    if (m->seq != MOBY_POSE_KEPT) {
        frame = m->cur_frame_data;
    } else {
        frame = m->next_frame_data;
    }
    if (m->anim_time == 0.0f) {
        return IntToFloat(frame->number) * 0.0625f;
    }
    if (m->seq != m->next_seq || m->frame > m->next_frame) {
        return IntToFloat(frame->number) * 0.0625f + m->anim_time;
    } else {
        AnimFrame *next = m->next_frame_data;
        float part = IntToFloat(frame->number) * (1.0f - m->anim_time);
        return (part + IntToFloat(next->number) * m->anim_time) * 0.0625f;
    }
}
__asm__(".section .text\n\tnop\n");

LINKER_REMNANT("asm/remnants/text", func_0020D928);

/* Lets a manipulator work on a joint of a moby, with no turn and scale 1 to start with. Does nothing when it is
   attached already. */
void AttachManipulator(Moby *m, int joint, Manip *manip) {
    unsigned char *list;

    if (manip->attached != 0) {
        return;
    }
    manip->joint = joint;
    manip->attached = 1;
    manip->quat.f[3] = 1.0f;
    manip->scale.f[0] = 1.0f;
    manip->scale.f[1] = 1.0f;
    manip->scale.f[2] = 1.0f;

    /* The list of the joint says which of the matrices in the scratchpad is its own. */
    list = ((unsigned char **)m->pclass->retarget_table)[manip->joint + 1];
    manip->matrix = list[*list + 4] * sizeof(float[4][4]) + SCRATCHPAD;

    manip->next = m->manips;
    m->manips = manip;
}

/* Takes a manipulator off a moby and clears it. */
void DetachManipulator(Moby *m, Manip *manip) {
    Manip *before;

    if (manip == 0) {
        return;
    }
    if (m->manips == manip) {
        m->manips = manip->next;
    } else {
        before = m->manips;
        while (before->next != 0 && before->next != manip) {
            before = before->next;
        }
        if (before->next == manip) {
            before->next = manip->next;
        }
    }
    FastMemSet(manip, 0, sizeof(Manip));
}

#define MOBY_BLEND_SLOTS 16
extern Moby *moby_blend_slots[MOBY_BLEND_SLOTS]; /* who uses each kept pose */

/* The place where the kept pose of a moby goes: the first one that is free or its own. -1 when all are taken. */
int find_moby_blend_slot(Moby *m) {
    int i = 0;
    Moby **slot = moby_blend_slots;
    do {
        if (*slot == 0 || *slot == m) {
            *slot = m;
            return i;
        }
        i++;
        slot++;
    } while (i < MOBY_BLEND_SLOTS);
    return -1;
}

/* Frees the kept poses of mobys that are gone or do not show them any more. */
void free_moby_blend_slots(void) {
    int kept_pose = MOBY_POSE_KEPT;
    Moby **slot = moby_blend_slots;
    int i = MOBY_BLEND_SLOTS - 1;
    do {
        Moby *m = *slot;
        i--;
        if (m != 0) {
            if ((m->state & MOBY_GONE) != 0 || m->seq != kept_pose) {
                *slot = 0;
            }
        }
        slot++;
    } while (i >= 0);
}

/* Writes the matrix of a joint of a moby to out (4 rows): its axes in the level, and its place. */
void get_moby_joint_matrix_in_level(Moby *m, int joint, float *out) {
    char rotation[64];
    int joints;
    float *place;
    float scale;

    scale = m->scale * (1.0f / 1024.0f);
    joints = joint;
    get_moby_joint_matrices(m, 1, &joints, out);
    place = out + 12;
    FastVecScale(place, place, scale);
    copy_matrix_rotation(rotation, &m->rot_row0);
    multiply_matrix(out, rotation, out);
    FastVecAdd(place, place, &m->pos);
}

/* Writes the places in the level of some joints of a moby, 16 bytes each. */
void get_moby_joint_places(Moby *m, int count, void *joints, char *out) {
    char *place = out;
    int left = count;
    float scale;

    scale = m->scale * (1.0f / 1024.0f);
    get_moby_joint_places_in_model(m, count, joints, out);
    if (left > 0) {
        do {
            FastVecScale(place, place, scale);
            left--;
            transform_vector_by_basis(place, place, &m->rot_row0);
            FastVecAdd(place, place, &m->pos);
            place += 16;
        } while (left != 0);
    }
}

LINKER_REMNANT("asm/remnants/text", func_0020DC38);

extern union PacketCursor moby_texture_tag_slot MACRO_ADDR;
extern union PacketCursor g_render_packet_cursor MACRO_ADDR;
extern int g_gs_texture_allocation_cursor MACRO_ADDR;

/* Puts the upload of the textures of the mobys into the list of what to send to the GS. The list jumps from the place
   that DrawMobysSetup kept free to here, and from the end of the upload back to just after that place. */
void DmaMobyTextures(void) {
    struct DmaTag *jump_over = g_render_packet_cursor.tag;

    g_render_packet_cursor.addr += 16;
    moby_texture_tag_slot.tag->tag = DMA_NEXT;
    moby_texture_tag_slot.tag->addr = g_render_packet_cursor.addr;
    moby_texture_tag_slot.tag->vif0 = 0;
    moby_texture_tag_slot.tag->vif1 = 0;
    if (draw_config[DRAW_CONFIG_MOBY_LIGHT] != 0 && draw_config[DRAW_CONFIG_MOBY_TEXTURES] != 0) {
        upload_used_moby_textures(g_gs_texture_allocation_cursor);
        VU1_texFlush();
    }
    g_render_packet_cursor.tag->tag = DMA_NEXT;
    g_render_packet_cursor.tag->addr = moby_texture_tag_slot.addr + 16;
    g_render_packet_cursor.tag->vif0 = 0;
    g_render_packet_cursor.tag->vif1 = 0;
    g_render_packet_cursor.addr += 16;
    jump_over->tag = DMA_NEXT;
    jump_over->addr = g_render_packet_cursor.addr;
    jump_over->vif0 = 0;
    jump_over->vif1 = 0;
}

extern int moby_class_rectify[]; /* the classes to patch; a negative number ends it */

/* One of the GIF packets of a moby class (MobyClass.gifs). */
typedef struct GifEntry {
    u8 textures[12]; /* which textures it uses; 255 ends them */
    s32 registers; /* 0x0C address of 64 bytes for each texture; the top bit is set for the last packet */
} GifEntry;

extern TexturePlace moby_gs_loc_stash[];

/* The registers of a texture in such a packet, as 32-bit words. */
#define TEX0_WORD 12
#define MIPTBP1_WORD 16
#define TEXTURE_WORDS 16

/* Tells the GIF packets of the mobys in moby_class_rectify where their textures are now. */
void PatchMobyGifs(void) {
    s32 *slot;
    s32 *next;
    GifEntry *gif;
    u8 *texture;
    u32 *registers;
    TexturePlace *place;

    for (slot = moby_class_rectify; *slot >= 0; slot = next) {
        MobyClass *class;

        next = slot + 1;
        class = moby_class_resources[*slot];
        gif = class->gifs;
        for (;; gif++) {
            registers = (u32 *)(gif->registers & 0x7FFFFFFF);
            texture = gif->textures;
            if (*texture != 255) {
                do {
                    place = &moby_gs_loc_stash[*texture];
                    if (place->image != 0) {
                        registers[TEX0_WORD] = (registers[TEX0_WORD] & ~GS_TEX0_BLOCK_BITS) | place->image;
                    }
                    if (place->mipmap != 0) {
                        registers[MIPTBP1_WORD] = (registers[MIPTBP1_WORD] & ~GS_TEX0_BLOCK_BITS) | place->mipmap;
                    }
                    texture++;
                    registers += TEXTURE_WORDS;
                } while (*texture != 255);
            }
            if (gif->registers < 0) {
                break;
            }
        }
    }
}

extern int g_hero_moby NOT_SDA;
extern float shadow_direction[] NOT_SDA;

/* Lets the shadows fall away from the light on the hero, nearly straight down. */
void update_shadow_direction(void) {
    float light[4];
    float yaw;

    get_moby_light_direction((void *)g_hero_moby, light);
    yaw = fast_arc_tan(light[0], light[1]);
    shadow_direction[0] = FastCos(yaw) * 0.14f;
    shadow_direction[1] = FastSin(yaw) * 0.14f;
    shadow_direction[2] = -0.99f;
}

extern int moby_shadows_enabled MACRO_ADDR;
extern union PacketCursor moby_shadow_tag_slot MACRO_ADDR;
extern char moby_shadow_callback_label[];
extern char shadow_command_stream[];

/* Puts the shadows of the mobys into the list of what to send to the GS, as DmaMobyTextures does with the textures.
   Without shadows the place that was kept free for the jump does nothing.
   KEPT: the cursor goes through `next`. */
void add_moby_shadows_to_chain(void) {
    struct DmaTag *jump_over;
    int next;

    if (moby_shadows_enabled == 0) {
        moby_shadow_tag_slot.tag->tag = DMA_CNT(0);
        moby_shadow_tag_slot.tag->addr = 0;
        moby_shadow_tag_slot.tag->vif0 = 0;
        moby_shadow_tag_slot.tag->vif1 = 0;
        return;
    }
    next = g_render_packet_cursor.addr;
    jump_over = (struct DmaTag *)next;
    next += 16;
    g_render_packet_cursor.addr = next;
    moby_shadow_tag_slot.tag->tag = DMA_NEXT;
    moby_shadow_tag_slot.tag->addr = g_render_packet_cursor.addr;
    moby_shadow_tag_slot.tag->vif0 = 0;
    moby_shadow_tag_slot.tag->vif1 = 0;
    build_shadow_command_stream();
    draw_shadow_volumes(shadow_command_stream);
    g_render_packet_cursor.tag->tag = DMA_NEXT;
    g_render_packet_cursor.tag->addr = moby_shadow_tag_slot.addr + 16;
    g_render_packet_cursor.tag->vif0 = 0;
    g_render_packet_cursor.tag->vif1 = 0;
    g_render_packet_cursor.addr += 16;
    jump_over->tag = DMA_NEXT;
    jump_over->addr = g_render_packet_cursor.addr;
    jump_over->vif0 = 0;
    jump_over->vif1 = 0;
    profile_draw_end(moby_shadow_callback_label, 8);
}

extern char normal_lut[];
extern int render_packet_end MACRO_ADDR;
extern int vu1_chain_safe_end MACRO_ADDR;

#define NORMAL_TABLE (SCRATCHPAD + 0x3800)
#define NORMAL_TABLE_SIZE 2048

/* Works out the skins of the mobys that moby_proc put in the list, with the table of normals in the scratchpad. */
void ProcessMobyAnimData(void) {
    flush_cache(0);
    FastMemCopy((void *)NORMAL_TABLE, normal_lut, NORMAL_TABLE_SIZE);
    MobyAnimProc(render_packet_end, vu1_chain_safe_end);
}

/* While the mobys are drawn, the scratchpad has for each class the distance of its nearest moby: how far ahead of the
   camera its bounds begin, in 1/1024, as a whole number (moby_proc). The textures of the class go by it. */
#define CLASS_DISTANCES (SCRATCHPAD + 0x3A00)
#define CLASS_DISTANCES_SIZE (224 * 4)

/* No moby of any class yet: all distances so large that any moby is nearer. */
void InitMobyClassDists(void) {
    FastMemSet((void *)CLASS_DISTANCES, (void *)0x40000000, CLASS_DISTANCES_SIZE);
}

extern char moby_backup_buffer[];

/* Keeps the distances while the scratchpad is used for something else. */
void StashMobyClassDists(void) {
    FastMemCopy(moby_backup_buffer, (void *)CLASS_DISTANCES, CLASS_DISTANCES_SIZE);
}

/* Puts the distances back. */
void RestoreMobyClassDists(void) {
    FastMemCopy((void *)CLASS_DISTANCES, moby_backup_buffer, CLASS_DISTANCES_SIZE);
}

extern unsigned short moby_vu1_data_qwc NOT_SDA;

extern int loaded_vu1_program MACRO_ADDR;
extern char moby_draw_vu0_micro_program[];
extern int g_gs_texture_allocation_start MACRO_ADDR;
extern char moby_texture_label[];
extern int moby_anim_head MACRO_ADDR;
extern int vu1_chain_limit MACRO_ADDR;

/* Before the mobys are drawn: sends their VU programs, sets the alpha test, and keeps a place free for the jump to the
   textures (DmaMobyTextures). */
void DrawMobysSetup(void) {
    int cursor;

    VU1_addDataRef(moby_vu1_data, moby_vu1_data_qwc);
    loaded_vu1_program = VU_PROGRAM_MOBYS;
    VU0_loadMicroProgram(moby_draw_vu0_micro_program);
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    cursor = g_render_packet_cursor.addr;
    moby_texture_tag_slot.addr = cursor;
    g_gs_texture_allocation_cursor = g_gs_texture_allocation_start;
    cursor += 16;
    g_render_packet_cursor.addr = cursor;
    profile_draw_begin(moby_texture_label, 1);
    moby_shadow_tag_slot.addr = 0;
    vu1_chain_limit = vu1_chain_safe_end - 64 * 1024;
    moby_anim_head = render_packet_end;
}

/* Draws the first `count` mobys of a list between DrawMobysSetup and DrawMobysCleanUp; -1 for all, up to the mark that
   ends the list. */
void DrawMobyList(int list, int count) {
    VU1_addGSregister(GS_REG_TEST, GS_TEST_ALPHA(96) | GS_FAIL_COLOUR | GS_DEPTH_CLOSER);
    flush_cache(0);
    RestoreMobyClassDists();
    moby_anim_head = moby_proc(list, moby_anim_head, count, 0);
    StashMobyClassDists();
    moby_anim_head -= 16;
}

extern void DmaMobyTextures(void);
extern void ProcessMobyAnimData(void);

extern char moby_draw_callback_label[];
extern char moby_skin_callback_label[];
extern int moby_glow_table_bytes MACRO_ADDR;

/* After the mobys are drawn: their textures, their skins and their shadows. */
void DrawMobysCleanUp(void) {
    profile_draw_begin(moby_draw_callback_label, 3);
    DmaMobyTextures();
    profile_draw_end(moby_draw_callback_label, 5);
    if (draw_config[DRAW_CONFIG_MOBY_LIGHT] != 0) {
        ProcessMobyAnimData();
        if (moby_glow_table_bytes != 0) {
            apply_moby_glow_colors();
        }
    }
    profile_draw_end(moby_skin_callback_label, 3);
    if (draw_config[DRAW_CONFIG_MOBY_LIGHT] != 0 && moby_shadow_tag_slot.addr != 0) {
        add_moby_shadows_to_chain();
    }
}

extern int moby_draw_enabled;
extern char vu_chain_overflow_message[];
extern void DrawMobysSetup(void);
extern void DrawMobysCleanUp(void);

/* Draws all mobys of the executable. */
void DrawMobys(void) {
    DrawMobysSetup();
    if (moby_draw_enabled != 0) {
        InitMobyClassDists();
        moby_anim_head = moby_proc((int)moby_instances, moby_anim_head, -1, 1);
        if (g_render_packet_cursor.addr > vu1_chain_limit) {
            STUB_printf(vu_chain_overflow_message);
        }
    }
    DrawMobysCleanUp();
}

LINKER_REMNANT("asm/remnants/text", func_0020E330);

/* Sets the light on a moby (Moby.light): the colour from bit 32 on, a row of the directional lights at bit 0, another
   one at bit 8, and how much of that one at bit 16.
   KEPT: the same shifts in both branches.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/rendering/commands/pack_render_command_fields.c, PackRenderCommandFields. */
void set_moby_light(Moby *moby, u64 color, u64 light, u64 second_light, u64 second_amount) {
    if (light) {
        color <<= 32;
        second_light <<= 8;
        second_amount <<= 16;
    } else {
        color <<= 32;
        second_light <<= 8;
        second_amount <<= 16;
    }
    {
        u64 packed;
        packed = color | light;
        packed |= second_light;
        packed |= second_amount;
        moby->light = packed;
    }
}

/* get_moby_light_direction: which way the light on a moby goes, away from its source. */
ASM_FUNC("asm/handwritten/text", func_0020E360);

/* advance_moby_animation: before the update of a moby: moves its animation on by a frame. */
ASM_FUNC("asm/handwritten/text", func_0020E3D0);
