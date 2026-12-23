/* Only in the US version. Runs all mobys for a frame, and while three buttons of the second pad and one of the first
   are held it also counts how long each class takes and prints a list, with the slowest class first.
   Adapted from Lombyte's project (GPL-3.0): src/overlays/shared/mobys/update_all_mobys_profiled.c,
   update_all_mobys_profiled. */
#define TIMER0_COUNT (*(volatile u32 *)0x10000000)
#define TIMER0_MODE (*(volatile u32 *)0x10000010)
#define PROFILE_BUTTONS 0x800000007L
#define MOBY_CLASSES 224

/* One of a moby class, in the data memory of VU1. */
typedef struct {
    s32 count;
    s32 ticks;
} ClassProfile;

#define CLASS_PROFILES ((ClassProfile *)0x11004000)

extern s32 profiled_frame __asm__("D_U_L00_0015F3F8") MACRO_ADDR;
extern unsigned long profile_pad_held __asm__("D_U_L00_0013CAE0") NOT_SDA;
extern s16 profiled_class_ids[] __asm__("D_L00_00197D80");
extern char profile_newline[] __asm__("D_U_L00_00160118") NOT_SDA;
extern char profile_frame_format[] __asm__("D_U_L00_001E90B0"); /* "*** frame %d ***" */
extern char profile_class_format[] __asm__("D_U_L00_001E90C8"); /* "class: %d count: %d cycles: %d Percent: %f" */
extern void STUB_printf();
extern Moby *build_resident_visibility_list(void);
extern float IntToFloat(int);
extern s32 float_to_double(float);

void func_U_L00_002648E0(void) {
    Moby *moby;
    ClassProfile *profile;
    s32 *counters;
    int i;
    int left;
    int next_ticks;
    int ticks;
    float total;
    float share;
    int cycles;
    int class_id;

    if ((profile_pad_held & PROFILE_BUTTONS) != PROFILE_BUTTONS) {
        update_visible_resident_objects();
        return;
    }
    STUB_printf(profile_newline);
    STUB_printf(profile_frame_format, profiled_frame);
    STUB_printf(profile_newline);
    TIMER0_MODE = 0x81;
    FastMemSet(CLASS_PROFILES, 0, MOBY_CLASSES * sizeof(ClassProfile));

    moby = updated_mobys = build_resident_visibility_list();
    while (moby != 0) {
        int spent;

        if ((signed char)moby->state >= 0) {
            TIMER0_COUNT = 0;
            if (!(moby->flags & MOBY_NO_ANIM)) {
                MobyAnimAdvance(moby);
            }
            /* inline asm: the same hook call as in link_and_update_all_mobys, for the same reason: GCC leaves both slots
               empty only next to asm */
            {
                int r;
                __asm__ volatile("beq %1,$0,1f\n\tmove $4,%2\n\tjal $31,%1\n1:"
                                 : "=r"(r)
                                 : "r"(moby->update), "r"(moby)
                                 : "$4", "$31", "memory");
            }
            if (!(moby->flags & MOBY_NO_BOUNDS)) {
                moby_build_matrix(moby);
            }
            spent = TIMER0_COUNT;
            counters = (s32 *)CLASS_PROFILES + moby->class_slot * 2;
            counters[0] = counters[0] + 1;
            counters[1] = counters[1] + spent;
        }
        moby = moby->next;
    }

    total = 0.0f;
    profile = CLASS_PROFILES;
    left = MOBY_CLASSES - 1;
    do {
        left--;
        if (profile->count != 0) {
            total += (float)profile->ticks;
        }
        profile++;
    } while (left >= 0);

    /* Each round prints the classes with this time, and finds the longest time below it. */
    ticks = 100000000;
    do {
        next_ticks = 0;
        profile = CLASS_PROFILES;
        for (i = 0; i < MOBY_CLASSES; i++, profile++) {
            if (profile->count != 0) {
                if (profile->ticks == ticks) {
                    cycles = (ticks << 5) / profile->count;
                    class_id = profiled_class_ids[i];
                    share = IntToFloat(ticks) / total;
                    share = share * 100.0f;
                    STUB_printf(profile_class_format, class_id, profile->count, cycles, float_to_double(share));
                    profile->count = 0;
                } else if (next_ticks < profile->ticks) {
                    next_ticks = profile->ticks;
                }
            }
        }
        ticks = next_ticks;
    } while (next_ticks != 0);
}
