# Strings of the executable

What the strings in the PAL v2.00 executable (`SCES_509.16`) say about the code: names of original source files, states
of the memory card menu, and messages. The list was made with Ghidra and is older than most other pages; the function
names were brought up to date later. [datamining.md](datamining.md) goes further and looks at the levels too.

The addresses are those in the executable. Each level lays the same strings out in its own way.

## 1. Names of original source files

| File | Address | What it shows |
|---|---|---|
| `hud.cpp` | `0x0015F7B8` | passed to the allocator with line 277 (`0x115`): the HUD |
| `loaders.cpp` | `0x0015FC70` | passed to the allocator with line 571 (`0x23B`): loading a level |
| `map.cpp` | `0x0015FE18` | the map |
| `/usr/local/989snd/ee/989snd.c` | `0x00153D78` | the sound library ([sound_driver.md](sound_driver.md)) |

There is no such string for the camera. `Camera_CollPrimTest WARNING! - grid out of bounds! (RAR)` at `0x001E7A50` names
a function of it.

## 2. States of the memory card menu

The table of names is at `D_001A04C0`, the names at `0x0015FE78` and `0x001E83F0`. In the C they are `enum CardMenuState`
(`include/enums/card_menu.h`); [ui.md](ui.md#the-memory-card) says what each does. The names in the executable:

```c
typedef enum {
    CS_INIT = 0,
    CS_GOOD_SAVE = 1,
    CS_WARNING = 2,
    CS_NOCARD = 3,
    CS_WAIT_FOR_CARD = 4,
    CS_UNFORMATTED = 5,
    CS_PROMPT_FORMAT = 6,
    CS_FORMAT_PENDING = 7,
    CS_FORMATTING = 8,
    CS_FORMATTED = 9,
    CS_CHECK_SAVE = 10,
    CS_CHECKING_SAVE = 11,
    CS_NOSAVE = 12,
    CS_PROMPT_CREATE_SAVE = 13,
    CS_CREATE_SAVE_PENDING = 14,
    CS_CREATING_SAVE = 15,
    CS_NEWCARD = 16,
    CS_FORMAT_FAILED = 17,
    CS_CREATE_FAILED = 18,
    CS_NO_ROOM = 19,
    CS_LOAD_FAILED = 20,
    CS_SAVE_FAILED = 21,
    CS_SAVING = 22,
    CS_PROMPT_BEGIN_UNFORMATTED = 23,
    CS_PROMPT_BEGIN_NOSAVE = 24
} CardState;
```

The numbers of the values in a save are in [disc_and_memory_card.md](disc_and_memory_card.md#what-a-save-holds), the
numbers of the items in `include/enums/item_id.h`, and the 256 bytes of a moby in `include/structs/moby.h`.

## 3. Functions with the most callers

In the executable alone, without the level code:

| Function | Address | Callers | What it is |
|---|---|---|---|
| `VU1_addGSregister` | 0x00234C98 | 48 | puts a GS register into the draw list |
| `flush_cache` | 0x00118D80 | 42 | kernel call: writes the caches back to memory |
| `sif_call_rpc` | 0x0011B4C8 | 41 | one RPC call to the IOP |
| `signal_semaphore` | 0x00118C90 | 39 | kernel call: gives a semaphore back |
| `enable_interrupts` | 0x0011D9A8 | 36 | lets interrupts come again |
| `disable_interrupts` | 0x0011D960 | 35 | stops interrupts |
| `SetupGifPaging` | 0x001F4630 | 34 | starts a part of the frame's drawing whose textures come with it |
| `DoGifPaging` | 0x001F4748 | 34 | ends that part: uploads all textures that it used |
| `msg_string` | 0x001FE540 | 33 | the text with a number, or `Paradox: This message does not exist` |
| `scale_game_frame_count` | 0x001F98C0 | 32 | a time in frames, for 50 or 60 Hz |
| `IntToFloat` | 0x001FA888 | 32 | a whole number to a float |
| `GetEffectTex` | 0x001F4868 | 29 | gives the GS setting (TEX0) of an effect texture |
| `truncate_float_to_s32` | 0x001FA898 | 28 | a float to a whole number |
| `FastVecScale` | 0x001F9C30 | 27 | a vector times a number |
| `snd_SendIOPCommandNoWait` | 0x0012E820 | 24 | one command to the sound driver |

## 4. Functions with a message

These functions print a message, which says what they are for:

| Function | Address of the text | Text |
|---|---|---|
| `topThread` (`func_001194C8`) | `0x001527E8` | `'## internel error in libkernl.a!'` |
| `sceTtyHandler` (`func_00119910`) | `0x00152838` | `'TTY: receive error'` |
| `cd_ncmd_prechk` (`func_00120D28`) | `0x00152FB0` | `'Ncmd fail sema cur_cmd:%d keep_cmd:%d'` |
| `cd_scmd_prechk` (`func_00121040`) | `0x00153010` | `'Scmd fail sema cur_cmd:%d keep_cmd:%d'` |
| `sce_mc_init` (`func_001236F0`) | `0x00153550` | `'bind error libmc'` |
| `sce_dbc_init` (`func_00124650`) | `0x001535D8` | `'libdbc: bind failed'` |
| `sceDbcSetWorkAddr` (`func_001247E8`) | `0x00153658` | `'sceDbcSetWorkAddr: rpc error'` |
| `sceDbcCreateSocket` (`func_00124858`) | `0x00153678` | `'sceDbcCreateSocket: rpc error'` |
| `sceDbcGetDepNumber` (`func_00124920`) | `0x001536B8` | `'sceDbcGetDepNumber: rpc error'` |
| `sceDbcReceiveData` (`func_00124A70`) | `0x001537A0` | `'sceDbcReceiveData: rpc error'` |
| `_waitBdecOut` (`func_001273A0`) | `0x00153888` | `'Error code detected(BDEC)'` |
| `_sliceA0` (`func_00127960`) | `0x00153928` | `'_sliceA0(): error happens'` |
| `do_csc2` (`func_0012A558`) | `0x00153AB0` | `'CSC handler error'` |
| `mpeg_print_error` (`func_0012C420`) | `0x00153BD8` | `'[MPEG ERROR]%s'` |
| `scf_read_romver` (`func_0012D2A0`) | `0x00153D28` | `"Can't read rom error"` |
| `snd_StartSoundSystem` (`func_0012DB68`) | `0x00153D50` | `'error: sceSifBindRpc in %s, at line %d'` |
| `snd_GotReturns` (`func_0012DFB0`) | `0x00153D98` | `"989snd.c: Sif says RPC isn't busy, but we still don't have r"` |
| `snd_BankLoadByLoc` (`func_0012E060`) | `0x00153E20` | `'989snd.c: RPC collision!'` |
| `snd_BankLoadFromEE_CB` (`func_0012E1C8`) | `0x00153E20` | `'989snd.c: RPC collision!'` |
| `snd_SendIOPCommandAndWait` (`func_0012E688`) | `0x00153E20` | `'989snd.c: RPC collision!'` |
| `snd_SendIOPCommandNoWait` (`func_0012E820`) | `0x00153E20` | `'989snd.c: RPC collision!'` |
| `snd_SendCurrentBatch` (`func_0012EB18`) | `0x00153E20` | `'989snd.c: RPC collision!'` |
| `FormatMenuItemText` (`func_00208AB0`) | `0x0015FE68` | `'error'` |
| `memcard_Init` (`func_0020BAA8`) | `0x001E8690` | `'ERROR: could not init memcard lib'` |
| `start_audio_stream_read` (`func_00217628`) | `0x001E8980` | `'****Load file failed to start!****'` |
| `print_register_values_and_halt` (`func_00235218`) | `0x001E8D38` | `'DMAC(15) - Bus Error'` |
| `ErrMessage` (`func_0023BF48`) | `0x001612F8` | `'[ Error ] %s'` |
| `sceMpegGetPicture` (`func_0023E298`) | `0x001E8E80` | `'sceMpegGetPicture() decode error'` |

## 5. Looking up a string

- `python3 tools/dossier.py <func>` shows all strings that a function uses (from `config/strings.json`).
- `config/strings.tsv` lists all strings with their addresses.
