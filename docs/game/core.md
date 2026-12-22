# The libraries in src/core

`src/core/` is the code that every level shares and that is mostly not the game's own: Sony's SDK, the C library newlib
and the sound library 989snd. It is the text from `0x112380` to `0x12F580` in the PAL 2.00 executable. This page says
which library each folder is, what it offers and who in the game uses it. Each file's header comment has the details.

Tags: (seen in game code) is what the matched C does. (public) comes from public documents: the headers and sources of
ps2sdk, newlib, or the MPEG standard. (assumed) has no proof. Statements without a tag are (seen in game code).

| Folder | Library | Offers | Users in the game |
|---|---|---|---|
| `startup/` | SDK start code, and two files of the game | `_start`, the main loop, the V-sync callback | everything |
| `kernel/` | `libkernl`, `libosd` | threads, semaphores, interrupts, caches, text output, SIF commands and RPC, files of the host PC, IOP memory | the movie player, `InitOnce`, the stash, the debug menu |
| `sif/` | `libkernl` | restart of the IOP, start of IOP modules | `system/initonce.c`, `system/init.c` |
| `cdvd/` | `libcdvd`; part of `libgraph` | reads from the disc, the clock; video mode | `system/initonce.c`, `system/loaders.c`, `audio/stream.c`, `movie/strfile.c`, `ui/pause.c` |
| `storage/` | `wad.cpp`, the game's own | reads that wait, over `libcdvd` | `system/initonce.c`, `system/space.c` |
| `gs/` | `libgraph`, `libdma` | display and drawing settings, images to and from video memory, V-sync, DMA channels | `render/framebuf.c`, `render/draw.c`, `render/vuchain.c`, the loaders, the cutscenes |
| `vu0/` | `libvu0` | a few vector and matrix functions | hero animation, vendor, `system/space.c` |
| `input/` | `libvib` | which vibration motors a pad has | `system/pad.c` |
| `mc/` | `libmc`, `libdbc`, `libpad2` | memory card files; controllers | `system/memcard.c`; `system/pad.c`, `audio/stream.c` |
| `mpeg/` | `libmpeg`, `libipu`, `libscf` | MPEG video; settings and local time of the console | `movie/`; `system/initonce.c`, `ui/pause.c`, `system/memcard.c` |
| `sound/` | 989snd | sound banks, sounds, streams | `audio/`, the loaders, the menus |
| `libc/` | newlib | text, memory, random numbers | `rand` in 35 files, `sprintf` in 16, `memset` in 14 |

`src/libgcc/` holds the compiler's own helpers (64-bit and double arithmetic) and lies between two parts of the kernel
library.

## How the libraries lie in the executable

The SDK libraries are archives of small object files. The linker took the members that the game needs, one after the
other, and filled the gaps between them with `0xCDCDCDCD`. That is how the borders of the files here were found. A file
often holds several members back to back, because a member that ends on an 8-byte border leaves no gap. Functions that
nothing calls were taken out; now and then their last word is left over (`LINKER_REMNANT`).

Three compilers made this code: Sony's 2.9-ee the SDK and newlib, the game's SN compiler the game's own files, and an
SN assembler of its own the 989snd object ([build-fidelity.md](../build/build-fidelity.md)).

## Start of the program

1. `_start` (crt0) clears the registers and the zero data, sets up the stack and the heap, and runs `_InitSys`.
2. `_InitSys` patches the kernel: its own alarms, `ExecPS2` on the first consoles, TLB calls, and the top thread that
   wakes other threads for interrupt handlers.
3. `main` in `startup/boot.c` runs the start of the game. When that returns, `ParseBin` copies the next program, made
   of chunks with an address, a size and an entry each, into place, and `main` calls it. That repeats for ever.
4. `InitOnce` (`system/initonce.c`) starts the libraries
   ([disc_and_memory_card.md](disc_and_memory_card.md#start)).

## Two processors

The game runs on the EE. The IOP, the PS2's second processor, has the drive, the controllers, the memory card and the
sound chip. The link between them is the SIF. `kernel/kprintf.c` has its three layers:

- DMA: copies a block to the memory of the other side.
- Commands: a small packet with a number; the other side runs the handler for that number.
- RPC, a remote call: a client on the EE binds to a server on the IOP by the server's number, then calls its functions
  with a block of data and gets a block back. A call can wait or go on; `sceSifCheckStatRpc` says whether it is done.

The servers that the game binds to:

| Server | Library | For |
|---|---|---|
| `0x80000001` | file calls | files of the host PC; used only by the debug menu and the screenshots |
| `0x80000003` | IOP memory | room for a module that is to be started |
| `0x80000006` | module loader | starting it |
| `0x80000400` | `libmc` | memory card |
| `0x80000592`, `0x80000593`, `0x80000595`, `0x8000059A` | `libcdvd` | start, S commands, N commands, "disc ready" |
| `0x80000900`, `0x8000091B` | `libdbc` | controllers |
| `0x123456`, `0x123457` | 989snd | sound commands; bank loads and disc reads |
| `0x11` | the game's stash | see `system/stash.c` |

What the IOP writes lands behind the EE's data cache. So the code reads answers through the uncached address
(`address | 0x20000000`) or calls `flush_cache` first.

## Kernel library

The system calls have a stub each in `kernel/libkernl_glue.c`. Threads are rare in this game: the only ones are those of
the movie player and the kernel library's top thread. Everything else runs in the main thread and in interrupt handlers.

`kprintf` prints to the serial port, `scePrintf` to the console of a development kit (DECI2). On a retail console
nobody sees either. The file calls (`sceOpen`, `sceRead`, ...) work on the host PC, and on `rom0:` for the version of
the boot ROM.

## Graphics library

`libgraph` fills in packets and sends them. The game uses it for the frame around the picture: the two frame buffers, the
video mode, images for the menus and loading screens, and the wait for V-sync. The scene itself goes through the game's
own code: `render/vuchain.c` builds a DMA chain and starts it with `sceDmaSend`.

`gs/vif1_gif_reset.c` is not identified. It does what `libgraph`'s `sceGsResetPath` and `sceGsSyncPath` do (public), so
it is probably those (assumed).

## Console settings

`libscf`, in the second half of `mpeg/ipu.c`, reads the settings that the player made in the console's own menu. Bits
13-15 of the settings word are its version. It is 0 on the first Japanese consoles, which know two languages and no time
zone (public); for them the time zone is Japan's.

The console's clock runs in Japan's time. `sceScfGetLocalTimefromRTC` moves it by the time zone and summer time. It has
a bug: minutes are carried over only above 60, so when local time is ahead of Japan's, every whole hour shows as minute
60 of the hour before.

## C library

newlib's own heap serves only newlib; the game has its own memory areas. `rand` is newlib's:
`next = next * 1103515245 + 12345`, and the result is its low 31 bits. `srand` is called at the start of a level and by
the sky. The number of calls so far decides the next result, so anything that calls `rand` changes what comes after it.

`strstr` has the name `libc_strstr` here. `printf` is `libc_printf`, used only by 989snd.

## See also

- [sound_driver.md](sound_driver.md): 989snd and how the game uses it.
- [disc_and_memory_card.md](disc_and_memory_card.md): the disc, the start of the program and the save files.
- [movie.md](movie.md): the MPEG library.
- [asm-classification.md](asm-classification.md): which functions were assembly in the originals.
