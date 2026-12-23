# Code conventions

How the C is written and why. Most oddities below exist only because they
decide which instructions GCC 2.95 emits for the byte-exact build
([README](README.md#the-one-rule)). Layout: [architecture.md](architecture.md).

## 1. Symbol names

### Address names are permanent

| Form | What | Example |
|---|---|---|
| `func_<ADDR>` | executable function (core or game) | `func_001EC7C8` |
| `func_LNN_<ADDR>` | level function, address in its canonical (lowest) level `NN` | `func_L00_002180F8` |
| `D_<ADDR>` | executable or resident data (below 0x15F000, or the executable's own symbols) | `D_0013F450` |
| `D_LNN_<ADDR>` | level data in the replaced `main` range (0x15F000 and up), canonical level `NN` | `D_L17_00162108` |

**The symbol never changes**: the build and tools read address and level from
it ([overlays.md](../build/overlays.md) "Names"). `INCLUDE_ASM` lines, `__asm__`
labels always spell it. All other C uses the readable
macro (below), which tools map back through `tools/srcnames.py`.

### Readable names are macros on top

| File | Role |
|---|---|
| `config/names.tsv` | the table. Columns: `symbol`, `name`, `tier`, `source`, `evidence`, `alternatives` |
| `include/names.h` | **generated** by `python3 tools/names.py header`; `#define UpdateAllCameras func_001EC7C8`, in parts under `include/names/`. Never edit by hand |
| `config/names_local.tsv` | names this project gives from reading the code (functions and data), with evidence; `override` fixes a wrong imported name |
| `tools/names.py` | `build`, `local` (merge names_local.tsv), `header`, `apply-defs` (definitions use names), `apply` (bodies use names), `check`, lookup (`python3 tools/names.py UpdateAllCameras`) |

Tiers ([names.md](../contributing/names.md#tiers)): `recovered` (original identifier, e.g.
from mangled NTSC symbols) and `descriptive` (later name with evidence) go
into `names.h`; `candidate` (weaker) appears only in worker dossiers. Sources
are RaC1-only (the NTSC decomp, ReRAC, the PAL memory map), mapped to PAL by
function size alignment or fingerprints. Functions of the libraries in
`src/core` have the names of the libraries (`sceGsResetGraph`, `rand`).

Define, declare and call with the readable name. To add names: a row in
`names_local.tsv`, then `names.py local`, `header`, `apply-defs`, `apply`. `common.h` includes `names.h`, so both
spellings give the same object. Names are hints and can be wrong: trust the
comment and the code.

## 2. Declarations that steer codegen

### Second names (`__asm__` aliases)

One thing has one name. In some places the bytes need a symbol with another C type, or its address made in another
way, than the header has. Such a place declares a **second name** of the same symbol:

```c
/* include/overlays/shared/moby_ground_collision.h */
extern int sample_path(void *, void *, void *, void *, int, float);
/* KEPT: sample_path with the distance before the loop flag. The code of many callers has it in this order. */
extern int sample_path_dist_first(void *, void *, int *, float *, float, int) __asm__("func_L00_0025E860");
```

A `KEPT` comment says why, for one line or for a group. A second name that several files need is in a header, next to the
first. The name says the difference where that is easy; else a suffix (`_r`, `_v`, ...) only tells the two apart.

- A few functions are defined under a second name, as the file already calls them with another type:
  `u64 GetEffectTex_r(s32 index)`. Tools read `GetEffectTex_r` and `func_001F4868_r` as `func_001F4868`.
- `D_U_...`, `D_J_...` and `D_E1_...` labels are symbols of one version that have no name in the table. The C name of such
  a line is its only name.

`tools/tidy/real_names.py` (functions) and `tools/tidy/real_data_names.py` (data) look for second names that can go: they
try the real name, compile, and compare the code in all versions. Run them after a header gets a better type.
`real_names.py --since COMMIT` compares the code of all versions with that of a commit. The last proof is the image
check.

An alias names one existing symbol, never an expression
(`"D_0013E633 + 0xF1D"`) or a number ([queue.md](../agents/queue.md) "Rules");
hardware registers are `*(volatile int *)0x10000000`.

**New or reworked C adds no `__asm__`** (no second names, `_r` definitions,
`SDATA()` or asm statements; exceptions in [section 5](#5-pure-c-no-permuter)).
Use the file's own declarations, value casts, real symbol names and struct
copies. The second names that are left are those that the bytes need. Where
[levers.md](../agents/levers.md) or [queue.md](../agents/queue.md) still allow aliases, this
stricter rule wins.

### How a global is addressed: `$gp` vs `lui`

Retail reaches some globals via `$gp` (small data, base 0x166D00), others via
`lui`/`%lo`. With `-G2`, `include/common.h` macros pick the form per declaration:

| Macro | Expands to | Effect |
|---|---|---|
| `NOT_SDA` | `__attribute__((section(".data")))` | keeps a small global **out** of `$gp` addressing: `lui`/`lo` |
| `MACRO_ADDR` | `__attribute__((section(".sdata")))` | emits the unsplit macro `lw $2,D`, i.e. retail's one-register `lui $2` / `lw $2,%lo(D)($2)`. Loads only: a store can land in a delay slot ("macro used after .set nomacro") |
| `SDATA(sym)` | `__asm__(#sym "__gp") MACRO_ADDR` | a scalar of a level file's own small data with its real type, reached through `$gp` (`tools/check_macro_slots.py` equates the `sym__gp` label). Legacy |

Older idiom: `extern short D_x;` read as `*(float *)&D_x` or `*(int *)&D_x`
(2 bytes makes it small data at `-G2`; [agent-workflow.md](../agents/agent-workflow.md)).
A port reads these as plain globals of the cast-to type. One `MACRO_ADDR`
alias changes a symbol's form for the whole file, so every landing re-checks
the whole file.

### Fake bases

`hero_globals_base + 0xE1D` is the address of `g_hero`: base plus constant lands on a named global. The bases are labels
at odd addresses, and they keep an address in a register, as retail does. Use the real global.
`tools/tidy/fake_bases.py` does this file by file.

A function that stops matching without the base writes `VIA_BASE(g_hero)`. `include/via_base.h` has the base and offset
of each global, and `tools/tidy/via_base.py --write` turns `base + offset` into this form.

### Assembly stubs

Macros from `include/include_asm.h`:

| Macro | Meaning |
|---|---|
| `INCLUDE_ASM("asm/overlays", func_L00_00205158);` | assembles the retail `.s` in place: a function that is not in C. Those that are left are pieces of a function that the split of the program counts as one of their own |
| `ASM_FUNC(folder, name)` | original hand-written or VU0 assembly (`config/handwritten_asm.txt`); counts as finished |
| `LINKER_REMNANT(folder, name)` | dead-strip leftovers (`config/linker_remnants.txt`) |
| `INCLUDE_RODATA` | retail rodata included verbatim |

Empty under `M2CTX`/`PERMUTER`. `.s` files come from `tools/setup_asm.sh` and
are never committed ([asm-classification.md](asm-classification.md)). A
port supplies its own code for these (`nonmatching/functional/` has port-only C).

## 3. Shared headers

Use these, not private struct copies (fields: [data-structures.md](data-structures.md)):

| Header | Contents |
|---|---|
| `include/common.h` | `s8`..`u64`, `f32`, `f64`; `NOT_SDA`, `MACRO_ADDR`, `SDATA`; `qcopy`, `qcopy_nc`, `qzero`, `CpuSync`, `CpuSyncP`, `CpuEnableInt`, `CpuDisableInt`; includes `names.h` |
| `include/structs/moby.h` | `struct Moby` (0x100 bytes; `update` 0x74, `pvars` 0x78, `oclass` 0xA6) and `struct MobyClass` |
| `include/structs/hero.h` | `struct Hero` (`g_hero`) and its records (`HeroMotion`, `HeroState`, `HeroItemSlot`, `Manip`, `HeroHealth`, `HeroEase`, `HeroRandTimer`, `HeroVelocityKey`, `MobyTrail`) |
| `include/structs/pad.h` | `struct PadState` (0x350 bytes, `g_controller_state`) |
| `include/structs/vector.h` | `Vec4f`, `Vec4A` (16-byte aligned), `Vec4` (union moved with one `lq`/`sq`), `VecQuad` (128-bit integer) |
| `include/structs/disc.h` | `struct DiscTable` (`disc_table`) and `struct DiscFile` |
| `include/structs/records.h` | `AnimFrame`, `AnimSeq`, `ObjectRenderClass`, `VendorItemPrice`, `LevelState` |
| `include/callees.h` | prototypes of engine functions that three or more files declared the same way |
| `include/pvars/*.h` | the private data of mobys, by level or object ([pvars.md](pvars.md)); `moby_pvars.h`, adapted from Wrench, is not included by any source file today |
| `include/enums/*.h` | named numbers: classes, items, levels, hero states, texts |
| `include/structs/misc.h` | older shared structs |

`structs/moby.h`, `structs/hero.h`, `structs/pad.h` and `structs/vector.h` are adapted from Lombyte's headers
(MIT; see `THIRD_PARTY_NOTICES.md`). `unk_NN` fields are unknown, and
their comment says what is known. No C code touches a `pad_NN` field.

### Cast the value, not the field's address

Write `x = (s32)h->motion.unk_10;` / `h->field = (T)(v);`, not
`*(T *)&g_hero.pad_x`. An address cast folds the offset into the symbol (`%hi(g_hero+off)`) and
can change the code; value casts fixed about 60 hero mismatches in the header
pass. A cast into a `pad_` field means the field should be named in the header
([levers.md](../agents/levers.md) lever 15).

### Private views

Some files still have a struct of their own for a record that a shared header describes, because the shared fields have
other types there and would change the bytes. Such a view is marked `KEPT` or `FAKEMATCH` where the reason was found.
Shared views of the hero are in `include/structs/hero_views.h`. `python3 tools/tidy/conv.py FILE --target moby --dry`
lists what a view would become with the shared struct (also `hero`, `pad`, `camera` and `disc`). `config/ratchets.json`
counts the local structs that are left (`local_struct_typedefs`; most are vars of mobys, which belong in their file).

## 4. Comments and provenance

- Every function gets a one- or two-sentence comment: what it does and, if
  needed, why the C has its shape, e.g.
  `/* Hero state machine: per-frame movement and physics for the current hero state. */`
- Name what a number means where known (`/* 0x1C: frames left */`, class
  names next to oClass numbers).
- **Provenance notes are licence credit** (referenced from
  `THIRD_PARTY_NOTICES.md`): never delete or reword them, even in a tidy
  pass. Ported code ends its comment with e.g.
  `Adapted from Lombyte (GPL-3.0) for PAL: src/textbin/world/startlevel.c, startlevel.`
  or `... for PAL by OpenRAC's tools/port.py: <file>, <name>.`; headers
  (`include/structs/moby.h`, `include/structs/hero.h`) carry the same. Names inside them
  (`FUN_L04_002aee30`) are the source project's US names.
- Old stub comments are often wrong ([levers.md](../agents/levers.md) "Rules").

## 5. Pure C, no permuter

Rules for new C besides section 2's no-`__asm__` rule ([worker.md](../agents/worker.md),
[queue.md](../agents/queue.md#rules), [agent-workflow.md](../agents/agent-workflow.md),
current policy):

- Plain C. No register pins, artificial barriers (`__asm__("" : ...)`,
  `do { } while (0)`), `volatile` only to pin an order, or reads of
  never-assigned locals; a function that only matches that way is a near miss.
- No inline assembly inside a function, except:
  - the `include/common.h` helpers: `qcopy` / `qcopy_nc` (retail's
    `lq $2` / `sq $2` quadword copy, with and without a memory clobber),
    `qzero` (`sq $0`), `CpuSync`, `CpuSyncP`, `CpuEnableInt`,
    `CpuDisableInt`. Call them; don't copy their asm;
  - since 2026-10-17, functions whose retail code is VU0 (`v*.xyzw`,
    `qmtc2`/`qmfc2`, `lqc2`/`sqc2`, `vcallms`, `ctc2`/`cfc2`) or hand-written
    assembly.
- No decomp-permuter ([permuter.md](../agents/permuter.md) is unused); decompile by
  hand, led by Ghidra and the assembly.
- The build is fixed: no step that edits compiler output, no per-function
  flags. Options are per file, in `config/file_cflags.txt`.
- Never use Sony SDK source, samples or headers, or leaked material
  ([CONTRIBUTING.md](../../CONTRIBUTING.md) "Sources"). Never write a level
  address as a number: use the symbol (`D_L05_001B24D4`).

For the PC port: `qcopy(dst, src)` is a 16-byte copy, `qzero(p)` a 16-byte
clear, and the `Cpu*` helpers are ordering/interrupt instructions with no
effect on game logic; use host equivalents.

## 6. Verifying a change

Every change gets the check, also one that only touches comments or names: a slip of the hand in a comment can break the
C behind it, and a changed declaration can change code.

### From start to finish

You need the build once ([building.md](../build/building.md)): your own disc files in `baserom/`, the toolchain, and
`asm/` from `tools/setup_asm.sh`. All commands run from the root of the repository. On Windows leave
`bash tools/docker/run.sh` away.

1. Make the change in one file. For comments see [refactor.md](../contributing/refactor.md#comments).
2. Format it: `python3 tools/format.py` (needs `pip install clang-format==22.1.*`).
3. Check the file, by where it is:

   | You changed | Command | Good when |
   |---|---|---|
   | level code, `src/overlays/.../X.c` | `bash tools/docker/run.sh python tools/overlay_file_check.py src/overlays/.../X.c` | it ends with `1 files, 0 problems` |
   | a shared text, `include/overlays/shared/X.inc` | the same, with each `.c` file that includes it (`git grep -l X.inc -- src`); without file names it only looks at changed `.c` files | `0 problems` |
   | the executable, `src/game`, `src/core`, `src/libgcc` | `bash tools/docker/run.sh bash tools/build_sn.sh` | it ends with `image matches retail outside the decompiled near-misses (0 bytes differ inside them)` |
   | a header in `include/` | both: the build, and the check of the level files that include it | as above |
   | only `docs/` | `python3 tools/check_docs.py` | `every relative link works` |

4. Run the [quick checks](../build/building.md#quick-checks) that need no build.
5. Before a pull request: `bash tools/check_all.sh`. It builds everything, checks all versions of the game and writes the
   reports in `progress/` and `config/versions/`. Commit those together with the change. It needs the disc images of all
   four versions ([building.md](../build/building.md)).

Step 3 says that the bytes are the same: each function is compiled and compared with the retail game. For a change of
comments alone that is the proof that nothing broke. The other versions of the game are built from the same file, and
only step 5 checks them.

### More commands

| For | Command |
|---|---|
| All level files changed since the last commit | `bash tools/docker/run.sh python tools/overlay_file_check.py` |
| One candidate function | `bash tools/docker/run.sh python tools/try_func.py func_X cand.c [--diff]` |
| One function in another version | `bash tools/docker/run.sh python tools/version_src.py try --version jp func_X` |
| After pulling | `bash tools/docker/run.sh bash tools/setup_asm.sh` (regenerates `asm/`; stale asm causes mass mismatches) |
| Progress report | `bash tools/docker/run.sh python tools/gen_progress_report.py --no-build`, then `python3 tools/gen_progress_report.py --check` |

Several agents in one checkout: `tools/claims.py`
([agent-workflow.md](../agents/agent-workflow.md) "Several agents at once").

```sh
python3 tools/claims.py claim <owner> func_L05_002559DC   # before working on it
python3 tools/claims.py release <owner> func_L05_002559DC # giving up
python3 tools/claims.py lock <owner>                      # before writing src/
python3 tools/claims.py unlock <owner>                    # right after
```

## 7. Reading a typical level file

`src/overlays/shared/smoke_puff_projectiles.c` begins with a comment on what is in it, then the includes: `common.h`
first, then structs, enums and the headers of other files with functions it calls. After that come the structs of its mobys (`BlargShotVars`), and the functions, each with a comment and the declarations that only it
needs. Functions stay in retail's address order, so things that belong together can be far apart. The file name says
where the file is in link order or one thing in it, not all that it holds.

`Moby.pvars` (0x78, `u8 *`) is cast to the struct of the class, e.g.
`vars = (BlargShotVars *)m->pvars;` in `spawn_blarg_trooper_projectile`
([pvars.md](pvars.md)). Other spellings (`*(T **)&m->pvars`, `m->pvars + 0xC0`) stay as matched.
