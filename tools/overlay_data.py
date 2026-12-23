#!/usr/bin/env python3
"""
Level data in C (docs/build/overlays.md, "Level data"), with no retail bytes in the repository (LEGAL.md).

  python3 tools/overlay_data.py split      # cut the levels' data into blocks: the table and src/data/levels/
  python3 tools/overlay_data.py rewrite    # write src/data/levels/ again from the table, with names.h's names
  python3 tools/overlay_data.py set-type D_L00_001B2908=MenuPage ...   # give blocks a type from config/data_types.tsv
  python3 tools/overlay_data.py generate   # write build-sn/data_inc/lNN/<label>.inc from your own baserom/overlays/
  python3 tools/overlay_data.py objects    # the level data objects, for Makefile.sn
  python3 tools/overlay_data.py verify     # compare every compiled block with its level's bytes
  python3 tools/overlay_data.py check      # every row has its source file, and its source names it

Each level's program loads its own data records next to its code: lit, data, vtbl, camvtbl and sndvtbl
(docs/build/overlays.md, "Layout"). Every byte of them is a block in src/data/levels/lNN_<planet>/, except the
jump tables, which come with their functions (tools/overlay_asm.py). A block runs from an address that the
level's code names (its D_LNN_ labels in asm/overlays/ and src/overlays/, or the names include/names.h gives them)
or that a word of the level's own data points at, to the next one:

    u32 D_L00_0015F000[] DATA_SECTION(D_L00_0015F000) = {
    #include "data_inc/l00/D_L00_0015F000.inc"
    };

A block the name table names takes that name, as in src/data/ (docs/contributing/names.md):

    MenuPage pause_menu_default_page DATA_SECTION(D_L00_001B2908) = {

include/names.h turns the name back into the label, so the object does not change. When a name changes,
tools/names.py rename runs `rewrite` to write the new one, if the levels are dumped.

Its values come from an include file generated locally from your baserom/overlays/ (tools/overlays.py dump), so
they are never committed. A level is not linked yet ("Plan" step 4), so a pointer is still the number retail
holds. A block of only zeros needs no values: it is plain C.

Each file is compiled on its own, like the executable's src/data/, but never linked into the executable. `verify`
places every block at the address its section names and compares it with the level's bytes; with the jump tables,
the blocks cover every byte of the records exactly once. build-sn/data/levels/verified.json holds the result for
tools/gen_progress_report.py, which counts the levels' data in the game's data.

A block can also have a struct type from config/data_types.tsv, as in src/data/ (docs/build/building.md). `set-type`
gives it only when the block is whole records of the type and each field can hold its bytes; the file includes the
type's header.

config/overlays/data_in_c.tsv lists the blocks: label, element type (u32, u16, u8, float, char, or a type of
config/data_types.tsv), source file.
"""
import hashlib
import json
import math
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import data_in_c  # noqa: E402
import data_types  # noqa: E402
import names_header  # noqa: E402
from levels import LEVELS, NUM_LEVELS, dirname, title  # noqa: E402

TABLE = ROOT / "config/overlays/data_in_c.tsv"
DUMP = ROOT / "baserom/overlays"
ASM = ROOT / "asm/overlays"
SRC = ROOT / "src/overlays"
DATA_SRC = ROOT / "src/data/levels"
OUT = ROOT / "build-sn/data_inc"
BUILD = ROOT / "build-sn/data/levels"
VERIFIED = BUILD / "verified.json"
RECORDS = ("lit", "data", "vtbl", "camvtbl", "sndvtbl")  # the initialised ones; bss and text are not data
FILES = {"lit": "lit", "data": "data", "vtbl": "tables", "camvtbl": "tables", "sndvtbl": "tables"}
HEADER = "# Blocks of the levels' data with a C file (tools/overlay_data.py). No values here.\n# label\ttype\tsource\n"
LABEL = re.compile(r"\bD_L(\d{2})_([0-9A-F]{8})\b")
JTBL = re.compile(r"^dlabel (jtbl_L(\d{2})_([0-9A-F]{8}))\n(.*?)^enddlabel \1", re.S | re.M)
DEFINED = re.compile(r"(\w+)(?:\[\d*\])? DATA_SECTION\((D_L\d{2}_[0-9A-F]{8})\)")
PER_LINE = 8
ALIGNMENT = {2: "u16", 4: "u32"}  # the variable that DATA_ALIGNMENT makes for a gap of this size
SIZE = {"u32": 4, "float": 4, "u16": 2, "u8": 1, "char": 1}


def rows():
    """[(label, element type, source file)]"""
    if not TABLE.exists():
        return []
    lines = (line.split("\t") for line in TABLE.read_text().splitlines() if line and not line.startswith("#"))
    return [(label, element, source) for label, element, source in lines]


def table_digest():
    """A hash of the table and of the layouts its struct types have, to tell what `verify` checked."""
    types = ROOT / "config/data_types.tsv"
    return hashlib.sha1(TABLE.read_bytes() + types.read_bytes()).hexdigest()


def address(label):
    return int(label.rsplit("_", 1)[1], 16)


def level_of(label):
    return int(label[3:5])


def records(level):
    """{name: (address, bytes)} of LEVEL's initialised data records, from the dump."""
    folder = DUMP / f"level_{level:02d}"
    try:
        manifest = json.loads((folder / "manifest.json").read_text())
    except FileNotFoundError:
        sys.exit("*** no baserom/overlays/: run python3 tools/overlays.py dump (docs/build/building.md)")
    return {r["name"]: (r["address"], (folder / f"{r['name']}.bin").read_bytes())
            for r in manifest["records"] if r["name"] in RECORDS}


def jump_tables(cache={}):
    """{level: [(start, end, owner, targets)]}: the jump tables asm/overlays/ puts after their functions.

    When a function has several, splat runs each one to the end of the last, so a table stops where the next begins.
    """
    if cache:
        return cache
    if not ASM.is_dir():
        sys.exit("*** no asm/overlays/: run bash tools/setup_asm.sh")
    found = {level: [] for level in range(NUM_LEVELS)}
    for path in sorted(ASM.glob("func_*.s")):
        for m in JTBL.finditer(path.read_text()):
            words = re.findall(r"^\s*\.word\s+(\S+)\s*$", m.group(4), re.M)
            targets = [int(w[2:], 16) if w.startswith((".L", "0x")) else None for w in words]
            if None in targets:
                sys.exit(f"*** {path.name}: {m.group(1)} holds a word that is neither a label nor a number")
            found[int(m.group(2))].append((int(m.group(3), 16), path.stem, targets))
    for level, tables in found.items():
        tables.sort()
        starts = [start for start, _, _ in tables] + [1 << 32]
        cache[level] = []
        for (start, owner, targets), after in zip(tables, starts[1:]):
            targets = targets[:(after - start) // 4]
            cache[level].append((start, start + 4 * len(targets), owner, targets))
    return cache


def code_labels():
    """{level: {address}} of the D_LNN_ labels the level code names, in asm/overlays/ and src/overlays/, and of
    those include/names.h names: C writes a named label by its name, not its address."""
    out = {level: set() for level in range(NUM_LEVELS)}
    paths = sorted(ASM.glob("func_*.s")) + sorted(SRC.rglob("*.c"))
    for path in paths:
        for m in LABEL.finditer(path.read_text(errors="replace")):
            out[int(m.group(1))].add(int(m.group(2), 16))
    for label in readable_names():
        out[level_of(label)].add(address(label))
    return out


def blocks(level, recs, tables, labels):
    """[(record, start, end)] cutting the records at LABELS and around the jump TABLES."""
    spans = [(start, start + len(raw), name) for name, (start, raw) in recs.items()]
    inside = lambda a: any(s <= a < e for s, e, _ in spans)  # noqa: E731
    points = {a for a in labels if inside(a)}
    for name, (start, raw) in recs.items():
        points.add(start)
        for k in range(0, len(raw) - 3, 4):  # what the level's own words point at
            word = int.from_bytes(raw[k:k + 4], "little")
            if inside(word):
                points.add(word)
    cuts = set(points)
    for s, e, _, _ in tables:
        cuts |= {s, e}
        points = {p for p in points if not s <= p < e}
        points.add(e)
    out = []
    for s, e, name in spans:
        here = sorted(p for p in points if s <= p < e)
        ends = sorted(c for c in cuts if s < c <= e) + [e]
        for p in here:
            out.append((name, p, min(c for c in ends if c > p)))
    return out


def float_literal(word):
    """A C literal for a word holding a float, or None if it may not be one (as tools/data_in_c.py)."""
    value = struct.unpack("<f", word)[0]
    if not math.isfinite(value) or (value != 0 and not 1e-6 <= abs(value) <= 1e7):
        return None
    if value == 0 and word != b"\0\0\0\0":
        return None
    text = f"{value:.9e}f"
    return text if struct.pack("<f", float(text[:-1])) == word else None


def c_string(raw):
    """A C string literal for RAW (no NUL), or None if it is not printable text."""
    out = []
    for k, b in enumerate(raw):
        c = chr(b)
        if c in "\\\"":
            out.append("\\" + c)
        elif c == "\n":
            out.append("\\n")
        elif c == "\t":
            out.append("\\t")
        elif c == "?" and raw[k + 1:k + 2] == b"?":
            out.append("\\?")
        elif 0x20 <= b < 0x7F:
            out.append(c)
        elif b >= 0xA0:
            out.append(f"\\{b:03o}")  # the European versions' accented letters
        else:
            return None
    return '"' + "".join(out) + '"'


def element_of(start, raw):
    """The element a block is written with."""
    end = raw.find(0)
    if len(raw) >= 2 and end > 0 and not any(raw[end:]) and c_string(raw[:end]) is not None:
        return "char"
    if start % 4 == 0 and len(raw) % 4 == 0:
        words = [raw[k:k + 4] for k in range(0, len(raw), 4)]
        if any(any(w) for w in words) and all(float_literal(w) for w in words):
            return "float"
        return "u32"
    if start % 2 == 0 and len(raw) % 2 == 0:
        return "u16"
    return "u8"


def values(element, raw):
    if element == "char":
        return [c_string(raw[:raw.find(0)])]
    if element == "float":
        return [float_literal(raw[k:k + 4]) for k in range(0, len(raw), 4)]
    size = SIZE[element]
    return [f"0x{int.from_bytes(raw[k:k + size], 'little'):0{2 * size}X}" for k in range(0, len(raw), size)]


def render(found):
    """One value is a scalar's initialiser, more are an array's, and a string is its own (as tools/data_in_c.py)."""
    if len(found) == 1:
        return found[0] + "\n"
    return "".join(", ".join(found[i:i + PER_LINE]) + ",\n" for i in range(0, len(found), PER_LINE))


def readable_names():
    """{label: readable name} of the levels' data, from include/names.h (as tools/data_in_c.py)."""
    return {address: name for name, address in re.findall(r"(?m)^#define\s+(\w+)\s+(D_L\d{2}_[0-9A-F]{8})\s*$",
                                                          names_header.read(ROOT / "include/names.h"))}


def struct_types():
    """config/data_types.tsv's types, but for the plain elements, which a block keeps as they are."""
    return {name: layout for name, layout in data_types.load().items() if name not in SIZE}


def alignment_after(at, raw, size):
    """How many bytes after the last SIZE-byte record of a block are only alignment: GCC puts an aggregate on 8 bytes, so
    2 or 4 zeros before the next 8-byte boundary. 0 if the records fill the block, or the rest is something else."""
    tail = len(raw) % size
    fits = tail in ALIGNMENT and len(raw) > size and at % 8 == 0 and (at + len(raw)) % 8 == 0
    return tail if fits and not any(raw[-tail:]) else 0


def typed_values(element, at, raw, types):
    """A block's values as ELEMENT, a type of config/data_types.tsv, one per field (tools/data_in_c.py).

    The plain elements are not in that table; float is taken when all words can be written as floats.
    Raises ValueError if the block is not whole records of it, or a field cannot hold its bytes."""
    if element == "float":
        found = [] if at % 4 or len(raw) % 4 else values(element, raw)
        if not found or None in found:
            raise ValueError("not all of its words are floats")
        return found
    if element in ("u16", "u8"):
        if at % SIZE[element] or len(raw) % SIZE[element]:
            raise ValueError(f"{len(raw)} bytes do not divide into {element}")
        return values(element, raw)
    if element not in types:
        raise ValueError(f"{element} is not in config/data_types.tsv (tools/data_types.py learn)")
    size, fields = types[element][1], types[element][2]
    spans = sorted((offset, offset + width) for offset, _, width in fields)
    if any(raw) and any(later[0] < earlier[1] for earlier, later in zip(spans, spans[1:])):
        raise ValueError(f"{element}'s fields overlap (a union), so one value a field does not fit it")
    if at % 4 or len(raw) % 4 or len(raw) % size != alignment_after(at, raw, size):
        raise ValueError(f"{len(raw)} bytes is not a whole number of {size}-byte records")
    if at % 8 and len(raw) != size:
        raise ValueError("it is not on 8 bytes, and it is more than one record")
    words = [f"0x{int.from_bytes(raw[k:k + 4], 'little'):08X}" for k in range(0, len(raw), 4)]
    out = data_in_c.render_typed(words, fields, size)
    # a level is not linked yet, so a pointer field holds retail's number: say it is one
    return [f"(void *){value}" if fields[k % len(fields)][1] == "p" and value != "0" else value
            for k, value in enumerate(out)]


def declaration(label, element, raw, names, types):
    name = names.get(label, label)  # names.h makes a readable name the label again, so the object does not change
    inc = f'#include "data_inc/l{label[3:5]}/{label}.inc"'
    if element in types:
        count = len(raw) // types[element][1]
        start = element if element.endswith("*") else element + " "
        gap = alignment_after(address(label), raw, types[element][1])
        after = f"DATA_ALIGNMENT({label}, {ALIGNMENT[gap]});\n" if gap else ""
        if not any(raw):
            zero = "0" if count == 1 and element.endswith("*") else "{0}"
            return f"{start}{name}{'' if count == 1 else '[%d]' % count} DATA_SECTION({label}) = {zero};\n{after}"
        return f"{start}{name}{'' if count == 1 else '[]'} DATA_SECTION({label}) = {{\n{inc}\n}};\n{after}"
    count = len(raw) // SIZE[element]
    if element == "char":
        size = "" if raw.find(0) == len(raw) - 1 else str(len(raw))
        return f"char {name}[{size}] DATA_SECTION({label}) =\n{inc}\n    ;\n"
    if not any(raw):
        return (f"{element} {name} DATA_SECTION({label}) = 0;\n" if count == 1 else
                f"{element} {name}[{count}] DATA_SECTION({label}) = {{0}};\n")
    if count == 1:
        return f"{element} {name} DATA_SECTION({label}) =\n{inc}\n    ;\n"
    return f"{element} {name}[] DATA_SECTION({label}) = {{\n{inc}\n}};\n"


def source_of(level, record):
    return f"src/data/levels/{dirname(level)}/{FILES[record]}.c"


def write_file(level, recs, source, decls, headers):
    records_here = sorted({r for r in FILES if source_of(level, r) == source}, key=RECORDS.index)
    spans = "".join(f"   {r}: 0x{recs[r][0]:08X} to 0x{recs[r][0] + len(recs[r][1]):08X}\n" for r in records_here)
    head = (f"/* Level {level:02d} ({LEVELS[level][2]}), its data records\n{spans}"
            "   Each block runs from an address the level's code names, or its own data points at,\n"
            "   to the next; the jump tables come with their functions. A block takes its name from\n"
            "   include/names.h. Its values come from your own baserom/overlays (tools/overlay_data.py). */\n"
            '#include "common.h"\n' + "".join(f'#include "{header}"\n' for header in sorted(headers)))
    path = ROOT / source
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(head + "".join("\n" + d for d in decls))


def split():
    """Write config/overlays/data_in_c.tsv and src/data/levels/ from the dump and the level code."""
    tables, labels, names, types = jump_tables(), code_labels(), readable_names(), struct_types()
    given = {label: element for label, element, _ in rows() if element in types}
    table, counts = [], [0, 0]
    for level in range(NUM_LEVELS):
        recs = records(level)
        files, headers = {}, {}
        for record, start, end in blocks(level, recs, tables[level], labels[level]):
            base, data = recs[record]
            raw = data[start - base:end - base]
            label = f"D_L{level:02d}_{start:08X}"
            element = element_of(start, raw)
            source = source_of(level, record)
            if label in given:  # a type set-type gave stays while the block still fits it
                try:
                    typed_values(given[label], start, raw, types)
                    element = given[label]
                    headers.setdefault(source, set()).add(types[element][0])
                except ValueError as problem:
                    print(f"{label}: loses its type {given[label]}: {problem}")
            table.append((label, element, source))
            files.setdefault(source, []).append(declaration(label, element, raw, names, types))
            counts[0] += 1
            counts[1] += len(raw)
        for source, decls in files.items():
            write_file(level, recs, source, decls, headers.get(source, ()))
    TABLE.write_text(HEADER + "".join("\t".join(row) + "\n" for row in table))
    print(f"{counts[0]} blocks, {counts[1]} bytes of level data in {len({r[2] for r in table})} files")


def pieces(level, labels):
    """{label: its block's bytes} for LEVEL's blocks."""
    ends = block_ends(level, [address(label) for label in labels])
    out = {}
    for label in labels:
        base, raw = block_bytes(label)
        at = address(label)
        out[label] = raw[at - base:ends[at] - base]
    return out


def rewrite(table=None):
    """Write every file in src/data/levels/ again from the table, with the names include/names.h has now."""
    names, types = readable_names(), struct_types()
    by_level = {}
    for label, element, source in table or rows():
        by_level.setdefault(level_of(label), []).append((label, element, source))
    named = typed = 0
    for level, items in sorted(by_level.items()):
        recs = records(level)
        raw = pieces(level, [label for label, _, _ in items])
        files, headers = {}, {}
        for label, element, source in items:
            files.setdefault(source, []).append(declaration(label, element, raw[label], names, types))
            if element in types:
                if types[element][0]:  # a plain type has no header
                    headers.setdefault(source, set()).add(types[element][0])
                typed += 1
            named += label in names
        for source, decls in files.items():
            write_file(level, recs, source, decls, headers.get(source, ()))
    print(f"{sum(len(v) for v in by_level.values())} blocks written: {named} by a readable name, {typed} with a type "
          "from config/data_types.tsv")


def set_types(pairs):
    """LABEL=TYPE gives a block a type from config/data_types.tsv. One that does not fit stays as it is, and says why
    (as tools/data_in_c.py set-type)."""
    types = struct_types()
    wanted = dict(pair.split("=", 1) for pair in pairs)
    table = rows()
    unknown = sorted(set(wanted) - {label for label, _, _ in table})
    if unknown:
        sys.exit(f"*** not blocks of the table: {' '.join(unknown)}")
    out, given = [], 0
    for level in sorted({level_of(label) for label in wanted}):
        here = [label for label, _, _ in table if level_of(label) == level]
        raw = pieces(level, here)
        for label in here:
            if label in wanted:
                try:
                    typed_values(wanted[label], address(label), raw[label], types)
                    given += 1
                except ValueError as problem:
                    print(f"{label}: stays as it is: {problem}")
                    del wanted[label]
    for label, element, source in table:
        out.append((label, wanted.get(label, element), source))
    TABLE.write_text(HEADER + "".join("\t".join(row) + "\n" for row in out))
    rewrite(out)
    print(f"{given} blocks given a type")


def block_bytes(label, recs_cache={}):
    level = level_of(label)
    if level not in recs_cache:
        recs_cache[level] = records(level)
    at = address(label)
    for base, raw in recs_cache[level].values():
        if base <= at < base + len(raw):
            return base, raw
    sys.exit(f"*** {label} is in none of level {level:02d}'s data records")


def generate():
    """Write every block's values from your own dump."""
    table = rows()
    types = struct_types()
    by_level = {}
    for label, element, source in table:
        by_level.setdefault(level_of(label), []).append((label, element))
    written = 0
    for level, items in sorted(by_level.items()):
        out = OUT / f"l{level:02d}"
        out.mkdir(parents=True, exist_ok=True)
        for stale in out.glob("*.inc"):
            stale.unlink()
        raw = pieces(level, [label for label, _ in items])
        for label, element in items:
            at, piece = address(label), raw[label]
            if element != "char" and not any(piece):
                continue
            if element in types:
                try:
                    (out / f"{label}.inc").write_text(render(typed_values(element, at, piece, types)))
                except ValueError as problem:
                    sys.exit(f"*** {label}: its block is not {element}: {problem}")
                written += 1
                continue
            found = element_of(at, piece)
            # set-type may give a block u16 where its size would also allow u32
            if found != element and (element, found) not in (("u32", "float"), ("u16", "u32"), ("u16", "float")):
                sys.exit(f"*** {label}: its block is not plain {element}")
            (out / f"{label}.inc").write_text(render(values(element, piece)))
            written += 1
    print(f"wrote {written} include files to {OUT.relative_to(ROOT)}/lNN")


def block_ends(level, starts):
    """{start: end} of LEVEL's blocks: the next block, jump table or record end."""
    recs = records(level)
    stops = sorted(set(starts) | {s for s, _, _, _ in jump_tables()[level]}
                   | {b + len(raw) for b, raw in recs.values()})
    out = {}
    for s in starts:
        out[s] = next(x for x in stops if x > s)
    return out


def objects():
    return sorted({"build-sn/" + source[len("src/"):-len(".c")] + ".o" for _, _, source in rows()})


def verify():
    """Compare every compiled block with its level's bytes; check that blocks and jump tables cover the records."""
    from elftools.elf.elffile import ELFFile

    table = rows()
    tables = jump_tables()
    result, bad = {}, []
    seen = {}
    for obj in objects():
        path = ROOT / obj
        if not path.exists():
            sys.exit(f"*** {obj} is missing: build it (bash tools/build_sn.sh)")
        with open(path, "rb") as f:
            for section in ELFFile(f).iter_sections():
                m = re.fullmatch(r"\.data\.(D_L\d{2}_[0-9A-F]{8})", section.name)
                if not m:
                    continue
                label = m.group(1)
                size = section["sh_size"]
                ours = bytes(size) if section["sh_type"] == "SHT_NOBITS" else section.data()
                base, raw = block_bytes(label)
                at = address(label)
                exact = raw[at - base:at - base + size] == ours and at - base + size <= len(raw)
                seen[label] = (size, exact)
                if not exact:
                    bad.append(f"{label} ({obj}) differs from level {level_of(label):02d}'s bytes")
    missing = sorted({label for label, _, _ in table} - seen.keys())
    bad += [f"{label} is in the table but no object defines it" for label in missing]
    for level in range(NUM_LEVELS):
        recs = records(level)
        covered = []
        blocks_here = [(address(l), address(l) + s, s, e, l) for l, (s, e) in seen.items() if level_of(l) == level]
        covered += [(a, b) for a, b, _, _, _ in blocks_here]
        covered += [(s, e) for s, e, _, _ in tables[level]]
        jt_exact = {}
        for s, e, owner, targets in tables[level]:
            base, raw = block_bytes(f"D_L{level:02d}_{s:08X}")
            jt_exact[s] = raw[s - base:e - base] == b"".join(t.to_bytes(4, "little") for t in targets)
            if not jt_exact[s]:
                bad.append(f"jtbl_L{level:02d}_{s:08X} ({owner}) differs from level {level:02d}'s bytes")
        covered.sort()
        total = sum(len(raw) for _, raw in recs.values())
        spans = sorted((b, b + len(raw)) for b, raw in recs.values())
        at_end = 0
        for a, b in covered:
            if a < at_end:
                bad.append(f"level {level:02d}: 0x{a:08X} is covered twice")
            at_end = max(at_end, b)
        inside = sum(max(0, min(b, e) - max(a, s)) for a, b in covered for s, e in spans)
        if inside != total:
            bad.append(f"level {level:02d}: blocks and jump tables cover {inside} of {total} bytes")
        result[f"{level:02d}"] = {
            "title": title(level),
            "total": total,
            "blocks": [[l, s, e] for _, _, s, e, l in sorted(blocks_here)],
            "jump_tables": [[f"jtbl_L{level:02d}_{s:08X}", e - s, jt_exact[s], owner]
                            for s, e, owner, _ in tables[level]],
        }
    BUILD.mkdir(parents=True, exist_ok=True)
    VERIFIED.write_text(json.dumps({"table": table_digest(), "levels": result}, indent=1) + "\n")
    for line in bad[:20]:
        print("***", line)
    if bad:
        sys.exit(f"*** {len(bad)} problems in the levels' data")
    n = sum(len(v["blocks"]) for v in result.values())
    size = sum(s for v in result.values() for _, s, _ in v["blocks"])
    jt = sum(s for v in result.values() for _, s, _, _ in v["jump_tables"])
    print(f"PASS: all {n} level data blocks match their levels' bytes ({size} bytes); with the jump tables "
          f"({jt} bytes) they cover every byte of the 19 levels' data records")


def check():
    """Every row's source defines it, once; every block in src/data/levels/ has a row."""
    table = rows()
    sources = {}
    for label, _, source in table:
        sources.setdefault(source, set()).add(label)
    problems = []
    defined = {}
    names = readable_names()
    for path in sorted(DATA_SRC.rglob("*.c")):
        rel = path.relative_to(ROOT).as_posix()
        for name, label in DEFINED.findall(path.read_text()):
            defined.setdefault(label, []).append(rel)
            if name not in (label, names.get(label)):
                # a name names.h no longer has would make the object's symbol that name, not the label
                problems.append(f"{label}: {rel} calls it {name}, which include/names.h does not give it")
    types = struct_types()
    for label, element, source in table:
        if defined.get(label) != [source]:
            problems.append(f"{label}: defined in {defined.get(label, 'no file')}, the table says {source}")
        if element not in SIZE and element not in types:
            problems.append(f"{label}: its type {element} is not in config/data_types.tsv")
    problems += [f"{label}: {where} defines it but the table has no row" for label, where in defined.items()
                 if label not in {row[0] for row in table}]
    for line in problems[:20]:
        print("***", line)
    if problems:
        sys.exit(f"*** {len(problems)} rows of {TABLE.relative_to(ROOT)} disagree with src/data/levels/")
    print(f"{len(table)} blocks of level data in C")


def main():
    commands = {"split": split, "rewrite": rewrite, "generate": generate, "verify": verify, "check": check}
    command = sys.argv[1] if len(sys.argv) > 1 else ""
    if command == "objects":
        print(" ".join(objects()))
    elif command == "set-type":
        set_types(sys.argv[2:])
    elif command in commands:
        commands[command]()
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
