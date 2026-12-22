# Versions

This repository covers every release of the game we have. Each one is a version with its own
disc, its own byte-identical build from assembly, its own function inventory and its own progress
report, and they share one C source.

| Key | Report id | Release | Disc image (`baserom/`, yours, never committed) | Built and counted by |
| --- | --- | --- | --- | --- |
| `pal` | `SCES_509.16` | PAL (Europe) v2.00, the **primary** | `SCES_509.16.iso` (and `SCES_509.16`, the executable) | this repository (`tools/build_sn.sh`, `tools/gen_progress_report.py`), unchanged |
| `pal_v1` | `SCES_509.16_v1` | PAL (Europe) v1.00 | `SCES_509.16_v1.00.iso` | this repository (below) |
| `jp` | `SCPS_150.37` | NTSC-J v1.02 | `SCPS_150.37.iso` | this repository (below) |
| `us` | `SCUS_971.99` | NTSC-U v1.00 | `SCUS_971.99.iso` | this repository (below); the count ByteMatch shows is **the NTSC decomp**'s own, Lombyte's project (see the end) |

Both PAL discs have the same serial and boot file name (`SCES_509.16`); their builds differ, so
v1.00's report id is `SCES_509.16_v1`. ByteMatch (bytematch.dev/OpenRAC/rac1-decomp) reads one CI
artifact per version, `<id>_report`.

`tools/versions.py` is the table of versions. A new release (another region, a later disc)
slots in with one more `Version` row there: its key, report id, disc image name, boot file and the
executable's SHA-1. Every tool below takes `--version KEY`.

## The programs: dumps and their byte-identical build

    python3 tools/versions.py dump --version jp      # baserom/jp/SCPS_150.37, baserom/jp/overlays/level_NN/
    python3 tools/versions.py config --version jp    # config/versions/jp/programs.tsv (hashes, addresses, sizes)
    python3 tools/versions.py check                  # every dump against its committed programs.tsv
    python3 tools/version_build.py --version jp -P 16  # 20 programs from their assembly: MATCH each

A version's programs are its boot executable and the 19 level programs (the code overlays each
level loads over the executable's `main` segment, docs/build/overlays.md), read straight from the disc
image (ISO 9660 for the executable, the sector table of contents at sector 1500 for the levels;
all four discs lay it out the same way). `config/versions/<K>/programs.tsv` keeps each program's
SHA-1 as the disc stores it (a level's after WAD decompression), its entry point and each
section's address, size and SHA-1; `boot_layout.json` the executable's ELF and section headers.

`tools/version_build.py` writes each program as assembly, one `.s` per function as the version's
function table cuts it (`asm/versions/<K>/`, never committed), assembles it with the toolchain's
binutils 2.10-ee (`ee-as`, a Linux program: native on Linux, through `tools/docker/run.sh` on a
Mac), links every section at its address (`ee-ld`), puts the executable back together from its
layout and each level from its records, and compares the SHA-1 with the disc's. All 20 programs of
each of `pal`, `pal_v1` and `jp` (2026-10-21) and `us` (2026-10-23) give back the disc's bytes:

| Version | Executable SHA-1 | Programs that match |
| --- | --- | --- |
| `pal` | `79956931bd62fafd8d20fa2eae796dbaf2e15e83` | 20 of 20 |
| `pal_v1` | `553a7f6c2c7a004d384d77b7139accbc52242149` | 20 of 20 |
| `us` | `72fd1de379dafd8f243dceeb3be50980f3fd3cd5` | 20 of 20 |
| `jp` | `0df83877d53e19d69ec82038e2aaa227f643178f` | 20 of 20 |

The primary's own build (the C linked into the executable, `tools/build_sn.sh`; level C checked
function by function, `tools/overlay_check.py`) and its report are as they were.

## Counting the functions (`config/versions/<K>/functions.tsv`)

    python3 tools/version_map.py --version jp

Each version's code is cut and counted with the primary's rules (`tools/overlays.py`: `split()`,
the catalogue's identity of masked instructions, the US map's pairing, docs/build/overlays.md): each
code section is cut by `split()` and at the primary's functions found in it, so its functions are
cut as their counterparts are; each is paired with the primary's by identity, then in order between
those anchors by similarity; then the level functions are counted once each, whatever the number
of their places, exactly as the primary's catalogue counts them. Each row: its name (the
counterpart's, or `func_<TAG>_...` for code only this version has: `E1` for PAL v1.00, `J` for
NTSC-J, `U` for NTSC-U), its kind (`exe`, `shared`, `level`), size, fingerprint, counterpart,
how it was paired, and its places. `config/versions/pal/functions.tsv` is the primary's in the
same form.

| Version | Executable | Shared level code | Level-specific code | Total |
| --- | ---: | ---: | ---: | ---: |
| `pal` | 1,692 (465,644 bytes) | 1,959 (1,196,512) | 1,466 (2,051,332) | 5,117 (5,118 in the report) |
| `pal_v1` | 1,691 (460,224) | 1,927 (1,186,028) | 1,464 (2,047,412) | 5,082 |
| `jp` | 1,702 (467,616) | 1,935 (1,187,632) | 1,464 (2,051,012) | 5,101 |
| `us` | 1,701 (461,232) | 1,929 (1,186,380) | 1,464 (2,047,208) | 5,094 |

## Checking the C against a version (`config/versions/<K>/map.tsv`)

    python3 tools/version_check.py --version jp [--func NAME --diff]

The C is compiled by the primary build, each file with its own flags (`config/file_cflags.txt`). A
file that asks for the version, or that a version has its own definitions for, is also compiled
once for that version (below), and all its functions are checked from that object. Each C function is
placed where the version has its counterpart, and every relocation in it is resolved as the
primary's checkers resolve it (`tools/try_func.py`, `tools/overlay_check.py`, their %hi/%lo pairing
and their rule for identical copies of a function), giving the primary's address of what it refers
to; that address is translated to the version's, and the result is compared with the version's
bytes, byte for byte. References into the object's own `.rodata` stay masked, as `try_func.py`
masks them in the executable. The translation table comes from the code both versions share: each
pair of counterparts places a function, and each pair with the same instructions pairs every call
target, `$gp` offset and %hi/%lo address in it. `--version pal --self-test` runs the primary
against itself: every C function of `src/` comes out EXACT.

Statuses: `match` (EXACT), `asm` (the primary's original assembly, the same bytes here),
`joined` (a later piece of a joined function that matched), `differs` (the code here is not the
same: bytes the C builds differ outside relocated fields), `refs` (the same instructions, but they
refer to another function or datum here: code that differs in what it calls), `absent` (no
counterpart here), `nomatch` (the check could not place the C: a tool problem), `copy` (see below).

## Shared and version-specific C

Every function has one C source for every version: its file in `src/`. Where a version's bytes
differ, use the first of these that is easy to read:

1. **A value or a type with a form per version, in a header.** `TEXT_ID()` in `enums/text_id.h`
   gives a text its number in each version; `structs/memcard.h` leaves out a field the older
   versions lack. The C that uses them stays the same.
2. **`#if defined(VERSION_US)` in the shared file**, for a small piece of a function, with a comment
   on what the version does differently. The names are `VERSION_US`, `VERSION_PAL_V1` and
   `VERSION_JP`; the primary, PAL v2.00, defines none.
3. **The version's own definition of the function**, where the differences are many or spread out:

       src/versions/<K>/<path of the shared file without .c>/<function>.c

   holding that function alone, under the counterpart's name. `<K>` is the version's key, or
   `us_pal_v1` for a function that US and PAL v1.00 have in the same form: both are older than PAL
   v2.00, and where one differs from it the other mostly differs in the same way
   (`COMMON_FOLDERS` in `tools/versions.py`). A version has a function in one of its folders only.

`tools/version_src.py build --version K` compiles, with `VERSION_<K>` defined, every shared file
that tests a `VERSION_` macro, in the file or in a header it includes, and every file the version
has its own definitions for, with those put in place of the shared ones. It finds the files itself;
there is no list to keep. All go through the same pipeline and the same flags as the shared file:
a version can never build a function with options or a context its object did not have
(docs/build/build-fidelity.md applies unchanged).

An own definition that the shared C makes needless is a `copy`, and the check fails: delete it.

    bash tools/docker/run.sh python tools/version_src.py try --version jp func_X cand.c   # one candidate
    bash tools/docker/run.sh python tools/version_src.py try --version jp func_X          # the shared C itself
    bash tools/docker/run.sh python tools/version_clone.py --version jp                   # no model

`tools/version_clone.py` writes version-specific C without a model. It compiles and relocates the
shared C for the version as the check does and explains every word that differs, when the sizes
agree, by two kinds of edit: an immediate that is not relocated (a 50 Hz count against a 60 Hz
one, a field offset) takes the new value in every literal that spells the old one (the method
`tools/overlay_variants.py clone` uses for level variants); a relocated field that reaches another
address here (a call to a function this version changed or added, a table that moved) renames the
symbol it names, in that definition only, to the one at the version's address, with the replaced
symbol's declaration. Code and data only a version has are named `func_<TAG>_...` and
`D_<TAG>_...` (`E1`, `J`) and resolve to the version's own address. A candidate is kept only when
it is EXACT. It runs one function per worker, each worker with its own Wine prefix
(`RAC1_WINEPREFIXES`), and `--shard I/N` splits the list across machines.

On 2026-10-21 it gave 76 definitions for PAL v1.00 and 94 for NTSC-J. Many were later replaced by an `#if` in the shared
file. `differs` and `refs` in `config/versions/<K>/map.tsv` are functions that are not done in that version.

## Keeping the versions in step

    python3 tools/version_sync.py check    # CI, and part of tools/gen_progress_report.py --check
    python3 tools/version_sync.py run      # before each push (dumps and toolchain needed)

`check` needs no disc: it reads the committed tables. It fails when a version's map or report is
out of date with `src/` (a C function or a version-specific definition without its row, a row whose
source is gone), when a version-specific definition is a copy (the shared C, compiled for that
version, builds its bytes too: status `copy`), when the same code (one name, one fingerprint) is finished in one
version and not in another whose check did not find it different, or when the check could not
place shared C that a version shares (`nomatch`).

**Before each push**, after the primary's build and report (`bash tools/docker/run.sh bash
tools/build_sn.sh`, `... python tools/gen_progress_report.py --no-build`), run `python3
tools/version_sync.py run` (inside the container on a Mac): it checks the dumps, builds every
version's own objects, checks every C function against every version, carries a version's
own definition to the other versions with the same code (`carry`, kept only where EXACT), and
rewrites the maps and the reports (`tools/version_report.py`). A new match in `src/` therefore
reaches every version where the code is the same with no further step; commit what `run` changes
together with the C.

## The NTSC decomp

NTSC-U is a version like PAL v1.00 and NTSC-J: the shared C, its own definitions only where its
bytes differ (`src/versions/us/`), its build from assembly, its map and its report
(`progress/us/report.json`, our count). Its other decompilation is **the NTSC decomp**, Lombyte's
project by Mateusz Kłysz (https://github.com/mateuszklysz/Lombyte, GPL-3.0 since its a1379f57),
which builds and counts itself with its own compilers and tools. ByteMatch's `SCUS_971.99` figure
is the NTSC decomp's own count: CI generates its report from its tree and uploads it as
`SCUS_971.99_report`. We take its names (docs/contributing/names.md), and some of its structs and headers,
credited in THIRD_PARTY_NOTICES.md.

It is not part of this repository. It is pinned to one commit in
`config/versions/us/ntsc_decomp.txt` (`url commit`) and read from a cache outside the checkout,
`~/.cache/rac1-decomp/ntsc/<commit>/` (`RAC1_NTSC_DECOMP` moves the cache), a shallow fetch of
that one commit; `RAC1_NTSC_DECOMP_DIR` names a checkout of your own instead:

    python3 tools/ntsc_source.py path       # its checkout at the pin, fetched the first time (a few seconds)
    python3 tools/ntsc_source.py follow     # follow it: bump the pin to its HEAD and re-import (below)
    tools/build_ntsc.sh                     # its setup.sh, make elf and make overlays: PASS each
    python3 tools/version_sync.py ntsc      # config/versions/us/carry.tsv

**Following it.** `python3 tools/ntsc_source.py follow [COMMIT]` (default: its HEAD) fetches the
new commit, writes the pin, runs `tools/build_ntsc.sh` (skip with `--no-build` on a host without
its toolchain), `tools/version_sync.py ntsc`, and commits the pin with `carry.tsv` ("chore(ntsc):
follow the NTSC decomp to ..."); then `tools/names.py ntsc` and `rename`, committed on their own
("chore(names): the NTSC decomp's names at ..."). It ends by listing the functions the NTSC
decomp newly matched that are still open here.

`tools/build_ntsc.sh` runs the NTSC decomp's own entry points on Linux (its `setup.sh --elf`,
`make elf`, `make overlays`) in that checkout, taking the executable from `baserom/us/SCUS_971.99`
and the disc image from `baserom/SCUS_971.99.iso`; its header lists the settings for a host without
system Wine. At 6abcf077 it ends in `PASS: reconstructed boot ELF matches retail` and
`PASS: all 3002 overlay functions in C match retail` (with all 6,630 level data objects in C).

Nothing is committed into the NTSC decomp from here and nothing is pushed to it.
`tools/version_sync.py ntsc` reads its report (generated in its checkout) and our check of the C
against the NTSC-U bytes (`config/versions/us/map.tsv`), and lists in `config/versions/us/carry.tsv`
the functions with the same code matched on one side only: "to the NTSC decomp" (our C builds the
NTSC-U bytes, it has not matched them: a pull request on its repository) and "from the NTSC
decomp" (matched there, not here).

## Totals

On 2026-12-22, from `progress/`:

| Version | Functions finished | Code finished |
| --- | --- | --- |
| `SCES_509.16` (PAL v2.00) | 5,118 of 5,118 | 100.00% (3,713,584 of 3,713,584 bytes) |
| `SCES_509.16_v1` (PAL v1.00) | 5,082 of 5,082 | 100.00% (3,693,664 of 3,693,664 bytes) |
| `SCPS_150.37` (NTSC-J v1.02) | 5,101 of 5,101 | 100.00% (3,706,260 of 3,706,260 bytes) |
| `SCUS_971.99` (NTSC-U v1.00), our count (`progress/us/report.json`) | 5,014 of 5,094 | 95.89% (3,542,792 of 3,694,820 bytes) |
| `SCUS_971.99` (NTSC-U v1.00), the NTSC decomp's own count (on ByteMatch) | 4,244 of 4,244 | 100.00% (3,547,932 of 3,547,932 bytes) |

The NTSC decomp groups level copies and pieces differently, hence its 4,244 functions against our
5,094, and counts its level data objects in C as well (not shown here).
The code share of our NTSC-U trails its function share: the functions still to do
are the long ones whose size changed between releases (the menus and text code). `progress/<K>/report.json` and ByteMatch have the current numbers.
