/*
 * What the program does once, before anything else: InitOnce starts the hardware, the drivers and the libraries,
 * and InitMemSlots divides the memory behind the program. startlevel (bmain.c) calls it.
 *
 * initonce.cpp in the original source; text 0x201E10-0x202260. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "ee_timer.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "core/gs/vif1_gif_reset.h"
#include "core/cdvd/read.h"
#include "core/gs/dma_and_sync_v.h"
#include "core/startup/permcb.h"
#include "structs/disc.h"
#include "structs/gs_packet.h"
#include "structs/level_memory.h"
#include "game/render/draw.h"
#include "game/render/vuchain.h"
#include "asm_functions/executable.h"
#include "game/audio/sound.h"
#include "game/system/stub.h"
#include "game/system/memcard.h"
#include "core/cdvd/callbacks.h"
#include "core/gs/def_load_image.h"
#include "core/gs/load_image.h"
#include "game/system/stash.h"
#include "core/mpeg/ipu.h"
#include "core/sif/reset_iop.h"
#include "core/storage/wad.h"
#include "core/cdvd/commands.h"
#include "core/gs/gparam.h"
#include "game/system/init.h"
#include "game/system/bloaders.h"

extern char image_end_round_16k[];
extern int current_vu_chain MACRO_ADDR;
extern LevelMemory level_resource_buffers;

#define HUD_MEMORY 0x64000
#define CLASS_BUFFERS_SIZE 0x30000
#define DEBUG_MEMORY 0x7000000 /* what only the machines of the developers had */

/* Divides the memory behind the program for the levels (LevelMemory). KEPT: the order. */
void InitMemSlots(void) {
    int start = MEMORY_START(image_end_round_16k);
    int size = current_vu_chain;
    int second_list = start + size;
    int hud = second_list + size;
    int class_buffers = hud + HUD_MEMORY;
    int assets = class_buffers + CLASS_BUFFERS_SIZE;
    level_resource_buffers.start = start;
    level_resource_buffers.assets = (u8 *)assets;
    level_resource_buffers.assets_end = assets;
    level_resource_buffers.debug[0] = DEBUG_MEMORY;
    level_resource_buffers.debug[1] = DEBUG_MEMORY + 0x100000;
    level_resource_buffers.draw_lists[0] = start;
    level_resource_buffers.draw_lists[1] = second_list;
    level_resource_buffers.hud = hud;
    level_resource_buffers.class_buffers = class_buffers;
    level_resource_buffers.debug[2] = DEBUG_MEMORY + 0x200000;
}

extern void sceSifInitRpc(int);

extern void sce_sif_init_iop_heap(void);

extern int sce_fs_reset(void);

extern void init_pads(void);

extern char iop_reboot_image_path[]; /* "cdrom0:\\IOPRP243.IMG;1" */
extern char rebooted_iop_message[]; /* "Rebooted IOP\n" */
extern int pause_action_list_mode MACRO_ADDR;
extern int pal_mode MACRO_ADDR;
extern int vu0_micro_program;
extern DiscTable disc_table;
extern char D_1FF8000[];
extern char image_clear_buffer[];
extern char loaded_irx_modules_message[]; /* "loaded irx modules\n" */
extern int g_game_language MACRO_ADDR;
extern char unsupported_lang_message[]; /* "Unsupported language %d\n" */

#define LOAD_IOP_MODULE(n) \
    LoadIRXModule((void *)(files->iop_modules[n].offset + (int)files), (void *)(int)files->iop_modules[n].size)

#define MEMORY_END D_1FF8000
#define SYSTEM_CNF_SECTOR 289 /* the file SYSTEM.CNF */
#define SYSTEM_CNF_VIDEO_MODE 51 /* the first letter behind "VMODE = " in it: 'N' for NTSC, 'P' for PAL */

/* What sce_scf_get_language returns. */
enum SystemLanguage {
    SYSTEM_ENGLISH = 1,
    SYSTEM_FRENCH = 2,
    SYSTEM_SPANISH = 3,
    SYSTEM_GERMAN = 4,
    SYSTEM_ITALIAN = 5
};

/* g_game_language */
enum GameLanguage {
    LANGUAGE_ENGLISH = 0,
    LANGUAGE_FRENCH = 2,
    LANGUAGE_GERMAN = 3,
    LANGUAGE_SPANISH = 4,
    LANGUAGE_ITALIAN = 5
};

/* Starts everything, once: the IOP with its drivers, the video mode, the memory, the memory card, the sound and the
   font for debugging. The language is the one of the PS2.
   Adapted from Lombyte's project (GPL-3.0) for PAL: runtime/startup/init_once.c, init_once. */
void InitOnce(void) {
    unsigned char buf[2048];
    char *packed;
    int base;
    BootArchive *files;
    int is_pal;
    int language;

    sceGsResetPath();
    sceDmaReset(1);
    sce_cd_init(CDVD_INIT);
    sce_cd_disk_ready(0);
    do {
    } while (sce_sif_reboot_iop(iop_reboot_image_path) == 0);
    do {
    } while (sce_sif_sync_iop() == 0);
    STUB_printf(rebooted_iop_message);
    enable_cache(3);
    sceSifInitRpc(0);
    disable_interrupts();
    sce_sif_init_iop_heap();
    enable_interrupts();
    sce_cd_init(CDVD_INIT);
    sce_cd_disk_ready(0);
    sce_cd_mmode(2);
    sce_fs_reset();
    wad_GetSectors_FiiPv(SYSTEM_CNF_SECTOR, 1, buf);
    flush_cache(0);

    is_pal = buf[SYSTEM_CNF_VIDEO_MODE] != 'N';
    pause_action_list_mode = pal_mode = is_pal;
    memcard_get_name(buf);

    sceGsResetGraph(GS_RESET_ALL, 1, (pal_mode != 0) ? GS_MODE_PAL : GS_MODE_NTSC, 0);
    InitDma();
    SetPalMode();
    VU0_loadMicroProgram(&vu0_micro_program);
    load_disc_table();

    /* The packed file goes to the end of the memory, and unpacks to where the levels come later. */
    base = MEMORY_START(image_end_round_16k);
    files = (BootArchive *)(base + BOOT_ARCHIVE_OFFSET);
    packed = MEMORY_END - (disc_table.iop_modules.size << SECTOR_LOG2);
    wad_GetSectors_FiiPv(disc_table.iop_modules.sector, disc_table.iop_modules.size, packed);
    flush_cache(0);
    fast_decompress(packed, files);
    flush_cache(0);
    /* Number 5 is asked for twice, and 6 comes last; why is not known. */
    LOAD_IOP_MODULE(0);
    LOAD_IOP_MODULE(1);
    LOAD_IOP_MODULE(2);
    LOAD_IOP_MODULE(3);
    LOAD_IOP_MODULE(4);
    LOAD_IOP_MODULE(5);
    LOAD_IOP_MODULE(5);
    LOAD_IOP_MODULE(7);
    LOAD_IOP_MODULE(8);
    LOAD_IOP_MODULE(6);

    STUB_printf(loaded_irx_modules_message);
    sce_cd_disk_ready(0);
    init_pads();
    sceGsSyncVCallback(vsync_callback);
    current_vu_chain = BOOT_CHAIN_SIZE;
    InitMemSlots();
    sce_cd_disk_ready(0);
    memcard_Init();
    InitViewContext();
    UpdateViewContext();
    VU1_initChain();
    sce_cd_disk_ready(0);
    initialize_gameplay_sound_system();
    FastMemSet(image_clear_buffer, 0x80808080, 256 /* grey */);
    sceGsSetDefLoadImage(buf, 16379, 1, 0, 0, 0, 8, 8);
    flush_cache(0);
    sceGsExecLoadImage(buf, image_clear_buffer);
    wait_for_graphics_pipeline_idle(0, 0);
    LoadDebugFont();
    EE_TIMER1_MODE = EE_TIMER_RUN_SLOW;
    EE_TIMER1_COUNT = 0;
    initialize_sif_rpc();
    initialize_alpha_lookup_table();

    language = sce_scf_get_language();
    switch (language) {
        case SYSTEM_FRENCH:
            g_game_language = LANGUAGE_FRENCH;
            return;
        case SYSTEM_GERMAN:
            g_game_language = LANGUAGE_GERMAN;
            return;
        case SYSTEM_SPANISH:
            g_game_language = LANGUAGE_SPANISH;
            return;
        case SYSTEM_ITALIAN:
            g_game_language = LANGUAGE_ITALIAN;
            return;
        default:
            STUB_printf(unsupported_lang_message, language);
        /* fallthrough */
        case SYSTEM_ENGLISH:
            g_game_language = LANGUAGE_ENGLISH;
            return;
    }
}

LINKER_REMNANT("asm/remnants/text", func_00202258);
