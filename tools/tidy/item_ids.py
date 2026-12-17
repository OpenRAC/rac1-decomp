#!/usr/bin/env python3
"""
Use a name instead of a number for the ids of items.

  python3 tools/tidy/item_ids.py            # dry run: show counts
  python3 tools/tidy/item_ids.py --write
  python3 tools/tidy/item_ids.py --list     # show the sites

`hero_slot_item_id(3) == 2` becomes `hero_slot_item_id(3) == ITEM_HELI_PACK`. The names are in include/enums/item_id.h.
An enum member has the same value and type as the number, so the bytes do not change.

Rewritten: an index of a table of items, an argument that is an item id, a comparison or assignment of an item id, a
case of a switch over one, and the same for a local variable that only ever holds an item id.
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import text_ids as ti  # noqa: E402

ROOT = ti.ROOT
HEADER = ROOT / "include/enums/item_id.h"
INCLUDE = '#include "enums/item_id.h"'
NUM = r"(?<![\w.])(0x[0-9A-Fa-f]+|\d+)(?![\w.])"
TABLE = re.compile(r"\b(?:item_available|items_acquired|weapon_ammo_counts|item_info_table\w*|\w*item_defs(?:_\w+)?)\[" + NUM + r"\]")
CALL = re.compile(r"\b(?:grant_inventory_item|is_item_available|get_ammo)\w*\(" + NUM + r"(?=[,)])")
CALL_VALUE = r"\bhero_slot_item_id\w*\([^()]*\)"
FIELD_VALUE = r"(?:\.|->)(?:item_id|(?:pending_item|selected_item|saved_item)\[[^][]*\]|item_anim_item_id)"
VALUE = rf"(?:{CALL_VALUE}|{FIELD_VALUE})"
COMPARE = r"\s*(?:==|!=|<=|>=|<|>|=)\s*"
FUNCTION = re.compile(r"^[A-Za-z_][^\n;=#]*\([^;{]*\)\s*\{", re.M)


def names():
    """Item id to name, from the header. 0 stays a number: it is also "no" and "empty"."""
    return {int(v): n for n, v in re.findall(r"^    (ITEM_\w+) = (\d+)", HEADER.read_text(), re.M) if int(v)}


def matching(code, start):
    """Where the bracket that opens at start closes."""
    depth = 0
    for i in range(start, len(code)):
        depth += (code[i] in "([{") - (code[i] in ")]}")
        if depth == 0:
            return i
    return len(code)


def item_locals(body):
    """Local variables that get an item id and nothing else but plain numbers."""
    found = set()
    for name in set(re.findall(rf"\b(\w+) = [\w>.()*& -]*?{VALUE}(?=;)", body)):
        values = re.findall(rf"(?<![\w.>]){name}\s*(?:[-+*/|&^%]|<<|>>)?=(?!=)\s*([^;]*)", body)
        stepped = re.search(rf"(?<![\w.>]){name}\s*(?:\+\+|--|[-+*/|&^%]=|<<=|>>=)|(?:\+\+|--|&){name}\b", body)
        plain = all(re.search(rf"{VALUE}$", v) or re.fullmatch(r"-?\w+", v) and not re.search(r"[A-Za-z_]", v) for v in values)
        if plain and not stepped:
            found.add(name)
    return found


def rewrite(text, known):
    """(new text, the sites changed as (offset, old, new))."""
    code = ti.masked(text)
    found = {}

    def take(pattern, area, base):
        for m in re.finditer(pattern, area):
            found[base + m.start(1)] = m.group(1)

    def switches(value, area, base):
        for m in re.finditer(rf"\bswitch \((?:{value})\) \{{", area):
            end, at = matching(area, m.end() - 1), m.end()
            while at < end:
                if area[at] == "{":
                    at = matching(area, at)
                case = re.compile(rf"case {NUM}:").match(area, at)
                if case:
                    found[base + case.start(1)] = case.group(1)
                at += 1

    for m in TABLE.finditer(code):
        line = code[code.rfind("\n", 0, m.start()) + 1:m.start()]
        if not re.match(r"\s*(?!return\b|else\b|case\b)(?:\w+\s+)+\**$", line):  # else it is a declaration: an array size
            found[m.start(1)] = m.group(1)
    take(CALL, code, 0)
    take(VALUE + COMPARE + NUM + r"(?!\s*[-+*/%&|<]\s*\w)", code, 0)
    switches(rf"[^;{{]*?{VALUE}", code, 0)
    for m in FUNCTION.finditer(code):
        end = matching(code, m.end() - 1)
        body = code[m.end():end]
        for name in item_locals(body):
            take(rf"(?<![\w.>]){name}{COMPARE}{NUM}(?!\s*[-+*/%&|<]\s*\w)", body, m.end())
            switches(name, body, m.end())
    sites = [(at, old, known[int(old, 0)]) for at, old in sorted(found.items()) if int(old, 0) in known]
    for at, old, new in reversed(sites):
        text = text[:at] + new + text[at + len(old):]
    return text, sites


def add_include(text):
    if INCLUDE in text:
        return text
    includes = list(re.finditer(r'^#include "[^"\n]+"$', text, re.M))
    at = next((m.start() for m in includes if m.group() > INCLUDE and m.group() != '#include "include_asm.h"'), None)
    if at is None:
        return text[:includes[-1].end()] + "\n" + INCLUDE + text[includes[-1].end():]
    return text[:at] + INCLUDE + "\n" + text[at:]


def main():
    write, show = "--write" in sys.argv, "--list" in sys.argv
    known, total, files, shared = names(), 0, 0, set()
    for path in sorted((ROOT / "src").rglob("*.c")):
        name = path.relative_to(ROOT).as_posix()
        if name.startswith("src/data/"):
            continue
        text = path.read_text(errors="surrogateescape")
        new, sites = rewrite(text, known)
        if not sites:
            continue
        files += 1
        total += len(sites)
        if show:
            for at, old, value in sites:
                print(f"{name}:{text.count(chr(10), 0, at) + 1}: {old} -> {value}: "
                      + text[text.rfind("\n", 0, at) + 1:text.find("\n", at)].strip()[:110])
        if name.startswith("src/versions/"):
            # A version's function is compiled inside the shared file, which needs the include.
            shared.add("src/" + "/".join(name.split("/")[3:-1]) + ".c")
        else:
            new = add_include(new)
        if write:
            path.write_text(new, errors="surrogateescape")
    for name in sorted(shared):
        path = ROOT / name
        if write and path.exists():
            path.write_text(add_include(path.read_text(errors="surrogateescape")), errors="surrogateescape")
    print(f"{'changed' if write else 'would change'} {total} item ids in {files} files")


if __name__ == "__main__":
    main()
