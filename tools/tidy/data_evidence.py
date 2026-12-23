#!/usr/bin/env python3
"""
What the code says about the type of each block of data: the evidence for data_view_types.py and level_data_types.py.

  python3 tools/tidy/data_evidence.py D_L00_0015F050    # everything the code says about one address

Four things say a type:

- A declaration in C, also one that reaches the block by an __asm__ label, and one of a pointer.
- An instruction. A word that is only loaded and stored by the float unit is a float, and lh reads a signed short.
- The same function on another level. A function's copies differ only in their addresses (config/overlays/functions.tsv),
  so the address that a copy has where the first one names a variable is that variable on the copy's level.
- A pointer. What a `T *` variable, a table of them or a field of a record points at is a T.

Values that only look like floats, text or pointers say nothing.
"""
import bisect
import json
import re
import subprocess
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import data_in_c  # noqa: E402
import data_types as dt  # noqa: E402
import names_header  # noqa: E402
import overlay_data  # noqa: E402

address = data_in_c.address
FUNCTIONS = ROOT / "config/overlays/functions.tsv"
COMMENT = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)
DECLARATION = re.compile(r"^[ \t]*extern\s+([^;{}()=]+?)\s*(?:__asm__\s*\(\s*\"(\w+)\"\s*\)[^;{}]*)?;", re.M)
DECLARATOR = re.compile(r"(.*?)\b([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)$", re.S)
ATTRIBUTES = re.compile(r"\b(?:MACRO_ADDR|GP_REL|SDATA)\b|__attribute__.*", re.S)
INSTRUCTION = re.compile(r"^\s*/\*\s*[0-9A-F]+\s+([0-9A-F]{8})\s+([0-9A-F]{8})\s*\*/\s+(\S+)\s+(.*)$")
SYMBOL = re.compile(r"%(hi|lo)\((D_\w+?)(?:\s*\+\s*(0x[0-9A-Fa-f]+|\d+))?\)")
SAME = {"s32": "int", "signed int": "int", "f32": "float", "s16": "short", "signed short": "short", "u16": "unsigned short",
        "s64": "long", "u64": "unsigned long"}
BYTES = {"char", "unsigned char", "signed char", "u8", "s8"}
SAYS_NOTHING = BYTES | {"void", "double", "u32", "unsigned int"}
LUI = 0x0F
SCALARS = {"f32": ("f", 4), "float": ("f", 4), "s32": ("i", 4), "int": ("i", 4), "unsigned int": ("i", 4),
           "s16": ("i", 2), "short": ("i", 2), "u16": ("i", 2), "unsigned short": ("i", 2),
           "long": ("i", 8), "unsigned long": ("i", 8)}
LIST_OPENS_PAGE = 3  # MenuTextItem.action, enum MenuListAction in structs/menu.h
RAM = range(0x00100000, 0x02000000)
# What draws a menu screen: the type of the screen in structs/menu.h, and its size.
SCREENS = {"render_localized_ui_entry_list": ("MenuListScreen", 80), "draw_menu_text_list": ("MenuListScreen", 80),
           "draw_menu_label": ("MenuLabelScreen", 88), "draw_menu_resource_stream": ("MenuStreamScreen", 104),
           "draw_menu_stream_background": ("MenuStreamScreen", 104)}


def declared_in(text, address_of):
    """[(label, type, is an array)] of the extern declarations in one file's TEXT.

    address_of: {readable name: label}. A pointer's type ends in ` *`, a table of pointers is an array of that type.
    """
    out = []
    for m in DECLARATION.finditer(COMMENT.sub(" ", text)):
        body = ATTRIBUTES.sub(" ", m.group(1))
        if "," in body:
            continue
        d = DECLARATOR.match(" ".join(body.split()))
        if not d or not d.group(1).strip():
            continue
        typ = re.sub(r"\b(?:const|volatile)\b", " ", d.group(1))
        stars = typ.count("*")
        typ = " ".join(typ.replace("*", " ").split())
        if not re.fullmatch(r"(?:struct |unsigned |signed )?[A-Za-z_]\w*", typ):
            continue
        label = m.group(2) or address_of.get(d.group(2), d.group(2))
        if label.startswith("D_"):
            typ = SAME.get(typ, typ)
            out.append((label, typ + " " + "*" * stars if stars else typ, bool(d.group(3).strip())))
    return out


def declarations(address_of):
    """{label: Counter of (type, is an array)} across the code and headers."""
    out = subprocess.run(["git", "ls-files", "src", "include"], cwd=ROOT, capture_output=True, text=True).stdout
    found = defaultdict(Counter)
    for rel in out.split():
        if not rel.endswith((".c", ".h", ".inc")) or rel.startswith(("src/data/", "include/names", "src/libgcc", "src/versions/")):
            continue
        for label, typ, array in declared_in((ROOT / rel).read_text(errors="replace"), address_of):
            found[label][typ, array] += 1
    return found


def agreed(counter):
    """(type, is an array) that the views agree on, or None. Bytes and u32 are also how the code reaches any address, so
    they say nothing. `void *` and `char *` only say that it is a pointer, so a pointer to a real type goes before them."""
    useful = {(typ, array) for typ, array in counter if typ not in SAYS_NOTHING}
    types = {typ for typ, _ in useful}
    # `struct Moby` and `Moby` are one type
    plain = {typ.replace("struct ", ""): typ for typ in sorted(types, key=lambda t: t.startswith("struct "), reverse=True)}
    if len(plain) > 1 and all(typ.endswith("*") for typ in plain):
        real = {short: typ for short, typ in plain.items() if short.rstrip(" *") not in SAYS_NOTHING}
        plain = real or {"void *": "void *"}
    if len(plain) != 1:
        return None
    return next(iter(plain.values())), any(array for _, array in useful)


def from_instructions(ops):
    """The type of a variable that only these instructions reach, or None. An address that is taken can be anything."""
    if ops and ops <= {"lwc1", "swc1"}:
        return "float"
    if "lh" in ops and ops <= {"lh", "sh"}:
        return "short"
    return None


def relocations(text):
    """[(offset of the lui, offset of the low half, label, addend, instruction, its word)] of a function's assembly."""
    base, high, out = None, {}, []
    for line in text.splitlines():
        m = INSTRUCTION.match(line)
        if not m:
            continue
        at = int(m.group(1), 16)
        base = at if base is None else base
        s = SYMBOL.search(m.group(4))
        if s and s.group(1) == "hi":
            high[s.group(2)] = at - base
        elif s and s.group(2) in high:
            word = int.from_bytes(bytes.fromhex(m.group(2)), "little")
            out.append((high[s.group(2)], at - base, s.group(2), int(s.group(3) or "0", 0), m.group(3), word))
    return out


def addresses_in_copy(found, code):
    """{label: its address in a copy of the function}. found: relocations(), code: the copy's bytes.

    A label that the copy has at two addresses is left out: two variables of the copy's level share its place."""
    out, clash = {}, set()
    for high, low, label, addend, _, word in found:
        if low + 4 > len(code):
            continue
        upper, lower = (int.from_bytes(code[k:k + 4], "little") for k in (high, low))
        if upper >> 26 != LUI or lower >> 16 != word >> 16:
            clash.add(label)
            continue
        at = ((upper & 0xFFFF) << 16) + ((lower & 0xFFFF) ^ 0x8000) - 0x8000 - addend
        if out.setdefault(label, at) != at:
            clash.add(label)
    return {label: at for label, at in out.items() if label not in clash}


def level_texts():
    """{level: (address, bytes)} of the levels' code, from the dump."""
    out = {}
    for level in range(overlay_data.NUM_LEVELS):
        folder = overlay_data.DUMP / f"level_{level:02d}"
        record = next(r for r in json.loads((folder / "manifest.json").read_text())["records"] if r["name"] == "text")
        out[level] = record["address"], (folder / "text.bin").read_bytes()
    return out


def on_levels():
    """({level: {address: {labels}}}, {level: {address: {instructions}}}): where each variable of a function is on the levels
    that have a copy of the function, and the instructions that reach each address with no offset."""
    texts = level_texts()
    labels = defaultdict(lambda: defaultdict(set))
    ops = defaultdict(lambda: defaultdict(set))
    for row in FUNCTIONS.read_text().splitlines():
        if row.startswith("#"):
            continue
        name, kind, size, _, _, places = row.split("\t")
        path = ROOT / ("asm/nonmatchings/text" if kind == "exe" else "asm/overlays") / f"{name}.s"
        if not path.exists():
            continue
        found = [r for r in relocations(path.read_text(errors="replace")) if r[1] < int(size)]
        for place in places.split(","):
            level, at = int(place[:2]), int(place[3:], 16)
            base, code = texts[level]
            here = addresses_in_copy(found, code[at - base:at - base + int(size)])
            for label, address in here.items():
                labels[level][address].add(label)
            for _, _, label, addend, op, _ in found:
                if label in here:
                    # an access with an offset still says that this is not one plain number
                    ops[level][here[label]].add(op if not addend else "offset")
    return labels, ops


def function_names():
    """[(readable name, address name)] of the functions, from the name table."""
    return re.findall(r"(?m)^#define\s+(\w+)\s+(func_\w*[0-9A-F]{8})\s*$", names_header.read(ROOT / "include/names.h"))


def functions_on_levels():
    """{level: {address: readable name}} of every function of the levels, from the catalogue."""
    names = {address: name for name, address in function_names()}
    out = defaultdict(dict)
    for row in FUNCTIONS.read_text().splitlines():
        if not row.startswith("#"):
            name, _, _, _, _, places = row.split("\t")
            for place in places.split(","):
                out[int(place[:2])][int(place[3:], 16)] = names.get(name, name)
    return out


def executable_ops():
    """{label: {instructions}} of the executable's own code."""
    ops = defaultdict(set)
    for path in sorted((ROOT / "asm").rglob("*.s")):
        if path.relative_to(ROOT / "asm").parts[0] in ("data", "overlays"):
            continue
        for _, _, label, addend, op, _ in relocations(path.read_text(errors="replace")):
            ops[label].add(op if not addend else "offset")
    return ops


def pointee(typ):
    """`Moby *` -> `Moby`, or None when TYP is no pointer or does not say what it points at."""
    if not typ.endswith("*") or "(" in typ:
        return None
    inner = typ[:-1].strip()
    return None if inner in SAYS_NOTHING else SAME.get(inner, inner)


def shared_headers():
    """{path in include/: its text without comments}, but for the generated name headers."""
    return {path.relative_to(ROOT / "include").as_posix(): COMMENT.sub(" ", path.read_text(errors="replace"))
            for path in (ROOT / "include").rglob("*.h") if "names" not in path.parts and path.name != "names.h"}


def last_at(sorted_addresses, at):
    """The index of the last address that is not after AT, or -1."""
    return bisect.bisect_right(sorted_addresses, at) - 1


def header_of(typ, headers):
    bare = typ.replace("struct ", "")
    for rel, text in headers.items():
        if re.search(rf"\bstruct\s+{bare}\b\s*\{{", text) or re.search(rf"\}}\s*{bare}\s*;", text):
            return rel
    return None


def short_name(typ, headers):
    """`struct MenuPage` as `MenuPage`, if a header has a typedef of that name."""
    short = typ.replace("struct ", "")
    name = re.escape(short.rstrip(" *"))
    typedef = rf"(?m)^typedef struct \w+ {name};|^\}}\s*{name}\s*;"
    return short if short != typ and any(re.search(typedef, text) for text in headers.values()) else typ


def layout(typ, headers, cache, targets=None):
    """(header, size, fields) of a type, or None. targets: gets {offset: type} of its pointers (tools/data_types.py)."""
    if typ in cache:
        return cache[typ]
    if typ in SCALARS:
        kind, size = SCALARS[typ]
        result = ("", size, [(0, kind, size)])
    elif typ.endswith("*"):
        target = typ.rstrip(" *")
        header = "" if target in SCALARS or target in SAYS_NOTHING else header_of(target, headers)
        result = None if header is None else (header, 4, [(0, "p", 4)])
    else:
        header = header_of(typ, headers)
        try:
            result = dt.learn(f"{typ}:{header}", targets) if header else None
        except (ValueError, KeyError):
            result = None
    cache[typ] = result
    return result


def is_whole(at, raw, size, array):
    """Whether a variable can be the whole block: an array of whole records, or one record and at most its alignment."""
    if len(raw) == size or (size <= 4 and len(raw) <= 8 and len(raw) % size == 0):
        return True
    return array and len(raw) > size and len(raw) % size == overlay_data.alignment_after(at, raw, size)


def targets(raw, starts, end):
    """The blocks that a table of pointers points at. raw: its bytes, starts: {address: label}, end: where the next
    variable starts in it. None if a word in it is not a pointer."""
    out = []
    for k in range(0, min(len(raw), end) - 3, 4):
        word = int.from_bytes(raw[k:k + 4], "little")
        if word and word not in RAM:
            return None
        if word in starts:
            out.append(starts[word])
    return out


def field_targets(raw, size, fields, starts):
    """[(block, type)] that the pointer fields of whole records point at. fields: {offset: type of the pointer}."""
    out = []
    for record in range(0, len(raw) - size + 1, size):
        for offset, typ in fields.items():
            word = int.from_bytes(raw[record + offset:record + offset + 4], "little")
            if word in starts and pointee(typ):
                out.append((starts[word], pointee(typ)))
    return out


def opened_pages(raw, starts):
    """[(block, "MenuPage")] of the entries of a menu list that open a page: only there `param` is a page."""
    out = []
    for at in range(0, len(raw) - 11, 12):
        page = int.from_bytes(raw[at + 4:at + 8], "little")
        if int.from_bytes(raw[at + 2:at + 4], "little") == LIST_OPENS_PAGE and page in starts:
            out.append((starts[page], "MenuPage"))
    return out


def screen_type(raw, functions):
    """The kind of menu screen a block is, or None. A screen starts with its four functions; the one that draws it says
    which part of MenuScreen.data it has, and so how long it is. functions: {address: name} on this level."""
    words = [int.from_bytes(raw[k:k + 4], "little") for k in range(0, 16, 4)]
    typ, size = SCREENS.get(functions.get(words[1]), (None, 0))
    return typ if len(raw) == size and all(word == 0 or word in functions for word in words) else None


class Layouts:
    """The layouts of types, with what their pointers point at."""

    def __init__(self):
        self.headers = shared_headers()
        self.cache, self.pointers = {}, {}

    def name(self, typ):
        return short_name(typ, self.headers)

    def of(self, typ):
        """(header, size, fields), or None"""
        return layout(typ, self.headers, self.cache, self.pointers.setdefault(typ, {}))


def types_of(raw, labels, ops, declared, functions, layouts):
    """{block: (type, is an array, why, whether another variable starts in it)} for one program: a level or the executable.

    raw: {block: its bytes}, labels: {address: the labels it has in the code}, ops: {address: the instructions},
    functions: {address: name}."""
    starts = {address(label): label for label in raw}
    known = {}
    for at, names in labels.items():
        together = Counter()
        for name in names:
            together += declared.get(name, Counter())
        found = agreed(together)
        if found:
            known[at] = (*found, "declared")
        elif not any(typ not in SAYS_NOTHING for typ, _ in together):
            typ = from_instructions(ops.get(at, set()))
            if typ:
                known[at] = typ, False, "instruction"
    for label in raw:
        found = agreed(declared.get(label, Counter()))  # a block whose function has no assembly file
        if found:
            known.setdefault(address(label), (*found, "declared"))
        kind = screen_type(raw[label], functions)
        if kind and known.get(address(label), ("MenuScreen",))[0] in ("MenuScreen", "struct MenuScreen"):
            known[address(label)] = kind, False, "functions of a menu screen"
    marks = sorted(set(labels) | set(starts))
    holders = sorted(starts)
    queue = list(known)
    while queue:
        at = queue.pop()
        typ, array, _ = known[at]
        holder = holders[max(0, last_at(holders, at))]
        rest = raw[starts[holder]][at - holder:]
        after = next((m for m in marks[last_at(marks, at) + 1:]), at + len(rest)) - at
        if typ.endswith("*"):
            inner = pointee(typ)
            found = [(child, inner) for child in targets(rest, starts, after if array else 4) or ()] if inner else []
        else:
            typ = layouts.name(typ)
            learned = layouts.of(typ)
            if not learned:
                continue
            rest = rest[:after if array else learned[1]]
            found = (opened_pages(rest, starts) if typ == "MenuTextItem" else
                     field_targets(rest, learned[1], layouts.pointers[typ], starts))
        for child, inner in found:
            there = address(child)
            if there not in known and there not in labels:
                known[there] = inner, True, f"pointed at by 0x{at:08X}"
                queue.append(there)
    out = {}
    for at, (typ, array, why) in known.items():
        if at in starts:
            size = len(raw[starts[at]])
            inside = any(at < m < at + size for m in marks[last_at(marks, at) + 1:][:1])
            out[starts[at]] = typ, array, why, inside
    return out


def problem_with(label, raw, typ, learned, array, inside):
    """Why a block cannot take a type that the code gives it, or None."""
    if len(raw) != learned[1] and inside:
        return "the code reaches another variable inside it"
    if not is_whole(address(label), raw, learned[1], array):
        return "it is larger or smaller than the type"
    if address(label) % max(8 if width == 8 else 16 if kind == "q" else 1 for _, kind, width in learned[2]):
        return "the type needs another alignment"
    if typ.endswith("*") and targets(raw, {}, len(raw)) is None:
        return "it holds a word that is no pointer"
    return None


def main():
    label = sys.argv[1]
    names = {**data_in_c.readable_names(), **overlay_data.readable_names()}
    declared = declarations({name: address for address, name in names.items()})
    print("declared:", dict(declared.get(label, {})))
    if re.match(r"D_L\d\d_", label):
        labels, ops = on_levels()
        level, at = overlay_data.level_of(label), overlay_data.address(label)
        for other in sorted(labels[level][at]):
            print(f"the same variable: {other} {names.get(other, '')} {dict(declared.get(other, {}))}")
        print("instructions:", sorted(ops[level][at]))
    else:
        print("instructions:", sorted(executable_ops().get(label, ())))


if __name__ == "__main__":
    main()
