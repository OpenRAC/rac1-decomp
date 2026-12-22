/* Mobys of the levels: the animations that play on some of their joints (MobyAnimSlot), the places of their joints,
   their light and colour, and the step of their own animation. src/game/moby/mobyfunc.c has the rest of these for the
   mobys of the executable. Starts at 0x0024FD50 (was mobyfunc_0024FD50.c). */
#include "common.h"
#include "callees.h"
#include "structs/moby.h"
#include "structs/moby_anim.h"
#include "structs/music.h"
#include "structs/records.h"
#include "structs/voice.h"
#include "structs/collision_shape.h"
#include "include_asm.h"
#include "game/moby/mobyfunc.h"
#include "asm_functions/executable.h"
#include "game/system/stub.h"

extern int truncate_float_to_s32(float);

/* The number of the frame of a sequence (an AnimSeq) that is nearest to a time, or -1 when the time is after the last
   one. `time` is in frames of the sequence as it was made; not each of them is stored. */
int find_nearest_animation_sequence_entry(char *seq_in, float time) {
    AnimSeq *seq = (AnimSeq *)seq_in;
    s16 number = truncate_float_to_s32(time * 16.0f);
    s32 i;
    for (i = 0; i < seq->nframes; i++) {
        if (number < seq->frames[i]->number) {
            if (i > 0) {
                if (number - seq->frames[i - 1]->number < seq->frames[i]->number - number)
                    i = i - 1;
            }
            return i;
        }
    }
    return -1;
}
LINKER_REMNANT("asm/overlays", func_L00_0024FEF8);

/* Sets one of the capsules that a moby has for its collision: to a place in the level, with a radius and a height. This
   is how the moby of the hero gets their size in each frame. The units of the model are 1/1024 times the scale. */
void set_moby_collision_capsule(Moby *moby, int number, void *pos, float radius, float height) {
    float matrix[16];
    float local[4];
    /* KEPT: collision is read as a pointer. */
    CollisionShape *capsule = (CollisionShape *)(*(char **)&moby->collision + (number * sizeof(CollisionShape) + 16));
    float units = 1024.0f / moby->scale;
    matrix_from_basis_rows(matrix, &moby->rot_row0);
    FastVecSub(local, pos, &moby->pos);
    transform_vector(local, local, matrix);
    FastVecScale(local, local, units);
    qcopy(&capsule->place, local);
    capsule->at.length = height * units;
    capsule->place.f[3] = radius * units;
}

/* A piece of the model of a moby class. */
typedef struct ModelPiece {
    unsigned short *texture_places; /* 0x00 a head of two numbers (the first byte of the second one: how many points
                                       there are), then u and v of each point */
    int pad_04[3];
} ModelPiece;

/* The start of a MobyClass. */
typedef struct ClassModel {
    ModelPiece *pieces; /* 0x00 */
    unsigned char near_count; /* 0x04 of the model from near by */
    unsigned char far_count; /* 0x05 of the simpler one from Moby.lod_dist on; they come after the others */
} ClassModel;

/* Moves the texture of a moby class by (du, dv), on all mobys of the class: for tracks, belts and what flows. */
void offset_moby_class_point_pairs(ClassModel *class, int du, int dv) {
    int i;
    int piece_count = class->near_count + class->far_count;
    ModelPiece *piece = class->pieces;
    for (i = 0; i < piece_count; i++, piece++) {
        unsigned short *place = piece->texture_places;
        int points = ((unsigned char *)place)[2];
        int left;
        place += 2;
        if (points != 0) {
            left = points;
            do {
                place[0] = place[0] + du;
                place[1] = place[1] + dv;
                place += 2;
                left--;
            } while (left != 0);
        }
    }
}

#define ANIM_SLOTS 6
#define POSE_BUFFER_BYTES 5376 /* one for each slot */

extern MobyAnimSlot moby_animation_slots[];
extern char moby_animation_pose_buffers[];

/* Gives a moby an animation that plays only on some of its joints: list `joints` of its class. Returns the slot.
   BUG: when all six slots are used it takes the memory behind the last one. */
MobyAnimSlot *allocate_moby_animation_slot(Moby *moby, int joints) {
    int i = 0;
    MobyAnimSlot *slot;
    unsigned char *list;
    for (i = 0; i < ANIM_SLOTS && moby_animation_slots[i].used != 0; i++) {
    }
    slot = &moby_animation_slots[i];
    slot->used = 1;
    slot->joints = joints;
    joints = (short)joints;
    slot->pose = moby_animation_pose_buffers + i * POSE_BUFFER_BYTES;
    slot->pclass = moby->pclass;
    /* The list: its length, a byte, joint_count, a byte, so many joints; and then what joint_list is. */
    list = ((unsigned char **)moby->pclass->retarget_table)[joints + 1];
    slot->joint_count = list[2];
    slot->joint_list = list + (list[0] + 4);
    slot->next = moby->anim_slots;
    moby->anim_slots = slot;
    return slot;
}

/* Takes a slot from a moby, and sets the pointer to it to 0. Does nothing when that is 0 already.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay/state/0024eec0.c, FUN_L00_0024f0e8. */
void release_moby_animation_slot(Moby *moby, MobyAnimSlot **slot) {
    MobyAnimSlot *before;

    if (*slot == 0)
        return;
    if (moby->anim_slots == *slot) {
        moby->anim_slots = (*slot)->next;
    } else {
        before = moby->anim_slots;
        while (before->next != 0 && before->next != *slot)
            before = before->next;
        if (before->next == *slot)
            before->next = (*slot)->next;
    }
    FastMemSet(*slot, 0, sizeof(MobyAnimSlot));
    *slot = 0;
}
extern void Moby_BuildFramePacket(void *, int, int, int);
extern void moby_blend_anim_frames_to_spr(void *);

/* One frame of an animation slot: moves `blend` on, goes to the next frame of the sequence when that is over (and from
   the last one to the first), and works out the pose of the joints. */
void MobyAnim_StepBlend(void *unused_moby, MobyAnimSlot *slot) {
    float speed = slot->speed;
    slot->events = 0;
    if (speed != 0.0f && slot->blend_rate != 0.0f) {
        float blend = slot->blend + speed * slot->blend_rate;
        slot->blend = blend;
        if (speed > 0.0f) {
            if (blend > 0.99f && blend < 1.01f) {
                slot->blend = 1.0f;
            }
            if (slot->blend >= 1.0f) {
                int next_has_pose = slot->has_pose[1];
                do {
                    slot->has_pose[0] = next_has_pose;
                    slot->events |= MOBY_ANIM_NEXT_FRAME;
                    slot->frame = slot->next_frame;
                    if ((unsigned char)next_has_pose) {
                        slot->pose_buffers[0] = slot->pose_buffers[1];
                    }
                    slot->seq = slot->next_seq;
                    slot->next_frame++;
                    if (slot->next_frame >= ((AnimSeq *)slot->pclass->seqs[slot->next_seq])->nframes) {
                        slot->next_frame = 0;
                        slot->events |= MOBY_ANIM_LOOPED;
                    }
                    {
                        /* What is over 1 goes to the next frame, which can take another time. */
                        float over = (slot->blend - 1.0f) / slot->blend_rate;
                        float rate;
                        slot->blend = over;
                        rate = slot->pclass->seqs[slot->seq]->frames[slot->frame]->rate;
                        slot->blend_rate = rate;
                        slot->blend = over * rate;
                    }
                } while (slot->blend >= 1.0f);
            }
        }
    }
    if (slot->has_pose[0]) {
        Moby_BuildFramePacket(slot, slot->seq, slot->frame, (int)slot->pose_buffers[0]);
    } else {
        slot->pose_buffers[0] = (char *)slot->pclass->seqs[slot->seq]->frames[slot->frame];
    }
    if (slot->has_pose[1]) {
        Moby_BuildFramePacket(slot, slot->next_seq, slot->next_frame, (int)slot->pose_buffers[1]);
    } else {
        slot->pose_buffers[1] = (char *)slot->pclass->seqs[slot->next_seq]->frames[slot->next_frame];
    }
    moby_blend_anim_frames_to_spr(slot);
}

/* Starts sequence `seq` at `frame` in a slot, and goes to it softly in `frames` frames. The slot starts from the pose
   of the moby itself. With `step` it does the first frame at once.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/gameplay_state_0024eec0.c, FUN_L00_0024f3e0. */
void initialize_moby_animation_blend(Moby *moby, MobyAnimSlot *slot, s32 seq, s32 frame, s32 frames, s32 step) {
    slot->seq = moby->next_seq;
    slot->frame = moby->next_frame;
    slot->next_seq = seq;
    slot->next_frame = frame;
    slot->blend = 0;
    slot->speed = 1.0f;
    slot->blend_rate = 1.0f / (f32)frames;
    if (step)
        MobyAnim_StepBlend(moby, slot);
}

/* A frame of an animation as it is stored. */
typedef struct FrameData {
    f32 rate; /* 0x00 */
    short number;
    short quadwords; /* 0x06 its size, from `turns` on */
    char pad08[2];
    short scales; /* 0x0A how many joints also change their size */
    char pad0C[2];
    short moves; /* 0x0E how many change their place */
    u64 turns[1]; /* 0x10 a quaternion for each joint, of four shorts; then the scales, then the places */
} FrameData;

/* The same as get_moby_joint_matrices and others read it, with offsets. */
typedef struct FramePacket {
    char pad00[6];
    short quadwords; /* 0x06 */
    short scales_offset; /* 0x08 bytes from `turns` on */
    short scales; /* 0x0A */
    short moves_offset; /* 0x0C */
    short moves; /* 0x0E */
    u64 turns[1]; /* 0x10 */
} FramePacket;

/* What this reads of a MobyClass. */
typedef struct FrameSeq {
    char pad00[28];
    FrameData *frames[1];
} FrameSeq;
typedef struct FrameClass {
    char pad00[8];
    unsigned char joints; /* 0x08 how many */
    char pad09[19];
    unsigned char *joint_map; /* 0x1C after 4 bytes: for each joint its number in the other class */
    char pad20[40];
    FrameSeq *seqs[1]; /* 0x48 */
} FrameClass;
typedef struct FrameSlot {
    char pad00[20];
    FrameClass *pclass, *seq_class; /* 0x14, 0x18 as in MobyAnimSlot */
} FrameSlot;

extern void copy_memory_by_alignment(void *, void *, int);

/* KEPT: a second name, as the declaration above has other types. */
void func_L00_00250478_r(FrameSlot *slot, int seq, int frame, FramePacket *out) __asm__("func_L00_00250478");

/* Moby_BuildFramePacket: writes a frame of a sequence of another class (the slot's class_header) in the form that the
   class of the moby needs: the turn of each joint goes to the joint that it is for.
   Adapted from Lombyte's project (GPL-3.0) for PAL: overlays/shared/gameplay/state/0024eec0.c, FUN_L00_0024f440. */
void func_L00_00250478_r(FrameSlot *slot, int seq, int frame, FramePacket *out) {
    FrameClass *from = slot->seq_class;
    FrameClass *to = slot->pclass;
    int from_joints = from->joints;
    int to_joints = to->joints;
    FrameData *data;
    unsigned short scales;
    int bytes;
    int words;
    unsigned char *joint;
    u64 *turn;
    u64 *end;

    data = from->seqs[seq]->frames[frame];
    FastMemZero16(out, ((to_joints + 3) * 8) & 0xFF0);
    words = to_joints + data->scales;
    words += data->moves;
    out->scales_offset = to_joints * 8;
    {
        void *scales_from = &((u64 *)data)[from_joints + 2];

        out->quadwords = (words + 1) >> 1;
        scales = data->scales;
        out->scales = scales;
        out->moves_offset = (scales + to_joints) * 8;
        out->moves = data->moves;
        bytes = data->quadwords * 16 - from_joints * 8;
        if (bytes != 0)
            copy_memory_by_alignment(&((u64 *)out)[to_joints + 2], scales_from, bytes);
    }
    joint = slot->seq_class->joint_map + 4;
    turn = data->turns;
    if (from_joints != 0) {
        int left = from_joints;
        do {
            left--;
            ((u64 *)out)[*joint + 2] = *turn;
            joint++;
            turn++;
        } while (left != 0);
    }
    end = (u64 *)((char *)out + out->quadwords * 16);
    if (*end == 0)
        *end = 1;
    flush_cache(0);
}
#define KEPT_POSES 16

extern char kept_pose_owners[]; /* the moby of each kept pose, 0 none */

/* The place where the kept pose of a moby goes, for a blend that starts between two frames: the first one that
   is free or its own. -1 when all are taken. */
int SlotTable_Insert(int moby) {
    int i;
    for (i = 0; i < KEPT_POSES; i++) {
        int *owner = (int *)(kept_pose_owners + i * 4);
        if (*owner == 0 || *owner == moby) {
            *owner = moby;
            return i;
        }
    }
    return -1;
}
/* Not a function: it is a part of the code above. */
INCLUDE_ASM("asm/overlays", func_L00_00250700);

/* Writes the place in the level of a joint of a moby to `out`. */
void moby_point_position(Moby *moby, int joint, void *out) {
    char matrix[64];
    int joints;
    float units;

    units = moby->scale * (1.0f / 1024);
    joints = joint;
    get_moby_joint_matrices(moby, 1, &joints, matrix);
    FastVecScale(out, matrix + 48, units);
    transform_vector_by_basis(out, out, &moby->rot_row0);
    FastVecAdd(out, out, &moby->pos);
}

/* Writes the matrices in the level of `count` joints of a moby to `out`, 64 bytes each. */
void compute_selected_world_matrices(Moby *moby, int count, int *joints, char *out) {
    char moby_matrix[64];
    float units;
    int i;

    units = moby->scale * (1.0f / 1024);
    copy_matrix_rotation(moby_matrix, &moby->rot_row0);
    get_moby_joint_matrices(moby, count, joints, out);
    for (i = 0; i < count; i++) {
        multiply_matrix(out + i * 64, moby_matrix, out + i * 64);
        FastVecScale(out + i * 64 + 48, out + i * 64 + 48, units);
        FastVecAdd(out + i * 64 + 48, out + i * 64 + 48, &moby->pos);
    }
}

/* A place of the level with the light, the echo and the music that go with it. */
typedef struct EnvironmentSample {
    float pos[4]; /* 0x00 */
    int red; /* 0x10 the colour of the light there, 0 to 255 */
    int green;
    int blue;
    int light; /* 0x1C which of the lights from far away, as in Moby.light */
    int reverb_depth; /* 0x20 */
    unsigned char reverb_type; /* 0x24 */
    unsigned char reverb_delay;
    unsigned char reverb_feedback;
    unsigned char has_reverb; /* 0x27 0: the echo stays as it is */
    int music; /* 0x28 a track, below 0: it stays as it is */
    int pad2C;
} EnvironmentSample;

#define SAMPLE_RANGE 8.0f

extern int environment_sample_count MACRO_ADDR;
extern EnvironmentSample *environment_samples MACRO_ADDR;
extern char no_environment_sample_message[];
extern char cd_read_state[]; /* struct MusicStreamState */
extern SoundVoices voice_pool;

/* Gives a moby (the hero) the light of the nearest place that has a sample, and asks for the echo and the music that go
   with it. Called when the hero is put at a place, as at the start of a level. */
void apply_nearest_environment_sample(Moby *moby) {
    float way[4];
    float best = 999999.0f;
    float distance;
    int nearest = -1;
    int i;
    int offset;
    EnvironmentSample *sample;
    EnvironmentSample *echo;
    EnvironmentSample *music_of;
    SoundVoices *voices;
    struct MusicStreamState *music;

    for (i = 0; i < environment_sample_count; i++) {
        FastVecSub(way, &moby->pos, &environment_samples[i]);
        distance = FastVecLength(way);
        if (distance <= SAMPLE_RANGE && distance < best) {
            best = distance;
            nearest = i;
        }
    }
    if (nearest == -1) {
        STUB_printf(no_environment_sample_message);
        return;
    }
    /* KEPT: the address is worked out again for each part. */
    offset = nearest * sizeof(EnvironmentSample);
    sample = (EnvironmentSample *)(offset + (int)environment_samples);
    set_moby_light((u64 *)moby, moby->ambient_color = (sample->blue << 16) + (sample->green << 8) + sample->red, 0, 0,
                   0);
    *(int *)&moby->light = ((EnvironmentSample *)(offset + (int)environment_samples))->light;
    echo = (EnvironmentSample *)(offset + (int)environment_samples);
    if (echo->has_reverb != 0) {
        voices = &voice_pool;
        voices->reverb_depth = echo->reverb_depth;
        voices->reverb_type = echo->reverb_type;
        voices->reverb_delay = echo->reverb_delay;
        voices->reverb_feedback = echo->reverb_feedback;
        voices->reverb_commands |= REVERB_SET | REVERB_AUTO;
    }
    music_of = (EnvironmentSample *)(offset + (int)environment_samples);
    if (music_of->music >= 0) {
        music = (struct MusicStreamState *)cd_read_state;
        if (music->primary.state == STREAM_NONE) {
            /* KEPT: crossfade_state == 0 and requested_track == -1, read as one word. */
            if ((*(int *)&music->crossfade_state & 0xFFFFFF) == 0xFF0000) {
                *(unsigned short *)&music->primary.track = music_of->music;
            }
        }
    }
}

extern int g_current_level_index MACRO_ADDR;
extern unsigned char saved_mission_state[]; /* 16 for each level */


/* Marks a mission of this level as done. */
void mission_set_done(int mission) {
    if (mission != MISSION_NONE) {
        saved_mission_state[mission + g_current_level_index * 16] = MISSION_DONE;
    }
}

/* The light on a moby is in Moby.light, 64 bits: from the lowest byte on two numbers of lights from far away
   (each has two lights), and how much of the second one, 0 to 255; and from bit 32 on red, green and blue of its own
   colour of light, the ambient light: DrawMobys hands them on as 65536 + colour / 128, so 128 counts as 1 (assumed:
   added to the light of the two, as the 65536 makes a whole number of the sum).

   set_moby_color(moby, red, green, blue): sets this colour. */
ASM_FUNC("asm/overlays", func_L00_00251328);
/* get_moby_color(moby, red, green, blue): writes this colour to three addresses. */
ASM_FUNC("asm/overlays", func_L00_00251358);
/* The direction of the first light on a moby, in the second argument. */
ASM_FUNC("asm/overlays", func_L00_00251388);
/* The code above goes on here for a mix of two lights. */
INCLUDE_ASM("asm/overlays", func_L00_002513C8);
/* get_moby_light_color(moby, out): the colour of that light. */
ASM_FUNC("asm/overlays", func_L00_002513F8);
/* The same for a mix of two. */
INCLUDE_ASM("asm/overlays", func_L00_00251438);
/* moby_bounds_distance(moby, moby): how far it is between the bounds (Moby.bsphere) of two mobys, in units; below 0
   they touch. */
ASM_FUNC("asm/overlays", func_L00_00251468);
/* MobyAnimAdvance(moby): moves the animation of a moby on by a frame, before its update. */
ASM_FUNC("asm/overlays", func_L00_002514B8);
/* Parts of the code above. */
INCLUDE_ASM("asm/overlays", func_L00_00251570);
INCLUDE_ASM("asm/overlays", func_L00_00251628);
INCLUDE_ASM("asm/overlays", func_L00_002516C8);
