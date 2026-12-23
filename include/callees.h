#ifndef CALLEES_H
#define CALLEES_H

/* Functions defined in src/callees.c. */

#include "common.h"
#include "structs/vector.h"

struct Moby;
struct VoiceDefinition;

extern int libc_memcmp();
extern void set_alarm(int, void *, int);
extern int get_thread_id(void);
extern void delete_semaphore(int);
extern void set_osd_config_param(void *);
extern void get_osd_config_param(void *);
extern unsigned int sce_sif_get_reg(unsigned int);
extern int get_memory_size(void);
extern int libc_glue_sbrk();
extern void osd_set_syscall(int, int);
extern void osd_kernel_copy(int, void *, int);
extern int osd_get_syscall_entry(int);
extern void unpack_float(float *, int *);
extern int float_to_double(float);
extern void cd_delay_alarm_handler_base();
extern void cd_poweroff_handler_base(void);
extern void sceVu0Normalize(void *, void *);
extern void sceVu0UnitMatrix(float *);
extern void sceVu0RotMatrixZ(float *, float *, float);
extern void sceVu0RotMatrixX(float *, float *, float);
extern void sceVu0RotMatrixY(float *, float *, float);
extern void _dispRefImageField();
extern int sysbit_show(void *, int);
extern void FontPrintWindow(void *, long, void *, int, long, unsigned char *);
extern void raise_kernel_trap(void);
extern void spin_wait(int);
extern void FastMemZero16(void *, int);
extern void write_dma_channel(void *, int, int);
extern float square_root(float);
extern float clamp_float(float, float, float);
extern int clamp_vector_length(void *, void *, float);
extern float fast_arc_tan(float, float);
extern void euler_rotation_basis(void *, void *);
extern void multiply_matrix3x3(void *, void *, void *);
extern void multiply_matrix(void *, void *, void *);
extern void multiply_quaternions(void *, void *, void *);
extern void quaternion_nlerp(void *, void *, void *, float);
extern void quaternion_to_rotation_basis(void *, void *);
extern void draw_level_selection_map(int, int, int, int);
extern void get_moby_light_direction(void *, void *);
extern void refresh_moby_spatial_bounds(void *);
extern void get_moby_joint_places_in_model(void *, int, void *, void *);
extern void get_moby_joint_matrices(void *, int, int *, void *);
extern void MobyAnimProc(int, int);
extern void initialize_menu_stream_buffers(int);
extern s32 sound_update(void);
extern int allocate_voice_slot(struct VoiceDefinition *, unsigned int, struct Moby *, Vec4f *, int);

#endif /* CALLEES_H */
