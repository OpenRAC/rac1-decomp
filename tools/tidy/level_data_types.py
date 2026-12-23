#!/usr/bin/env python3
"""
Give the levels' data blocks the type that the code says they have (as data_view_types.py for the executable).

  python3 tools/tidy/level_data_types.py            # dry run: show what fits
  python3 tools/tidy/level_data_types.py --why      # and list each block with its evidence
  python3 tools/tidy/level_data_types.py --write

data_evidence.py says what counts as evidence. A declaration for one level holds on every level that has a copy of a
function that uses the variable. A block stays as it is when it is not whole records of the type, when it holds bytes that
a field cannot hold, or when the code reaches another variable inside it, because then the type is not that of the whole
block. Types have no bytes; `tools/overlay_data.py verify` compares every block afterwards.
"""
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/tidy"))
import data_evidence as ev  # noqa: E402
import data_types as dt  # noqa: E402
import overlay_data as od  # noqa: E402

UNTYPED = ("u32", "u16", "u8")


def main():
    names, types, layouts = {**ev.data_in_c.readable_names(), **od.readable_names()}, dt.load(), ev.Layouts()
    declared = ev.declarations({name: address for address, name in names.items()})
    labels, ops = ev.on_levels()
    functions = ev.functions_on_levels()
    pairs, refused, reasons, lost = [], Counter(), Counter(), Counter()
    by_level = {}
    for row in od.rows():
        by_level.setdefault(od.level_of(row[0]), []).append(row)
    for level, table in sorted(by_level.items()):
        blocks = od.pieces(level, [label for label, _, _ in table])
        found = ev.types_of(blocks, labels[level], ops[level], declared, functions[level], layouts)
        for label, element, _ in table:
            if element not in UNTYPED or label not in found:
                continue
            (typ, array, why, inside), raw = found[label], blocks[label]
            typ = layouts.name(typ)
            learned = layouts.of(typ)
            if not learned:
                refused["no layout"] += 1
                lost[typ] += 1
                continue
            try:
                problem = ev.problem_with(label, raw, typ, learned, array, inside)
                if problem:
                    raise ValueError(problem)
                od.typed_values(typ, od.address(label), raw, {**types, typ: learned})
            except ValueError as problem:
                if "--why" in sys.argv[1:]:
                    print(f"NO\t{label}\t{typ}\t{array}\t{len(raw)}\t{learned[1]}\t{problem}\t{why}")
                refused[re.sub(r"0x\w+|\d+|^.*?'s ", "N", str(problem))] += 1
                continue
            if typ not in od.SIZE:
                types[typ] = learned
            pairs.append(f"{label}={typ}")
            reasons[why.split()[0]] += 1
            if "--why" in sys.argv[1:]:
                print(f"{label}\t{typ}\t{len(raw)}\t{why}")
    print(f"{len(pairs)} blocks fit: {dict(reasons)}")
    print("stay as they are:", dict(refused))
    print("types with no layout in a shared header:", lost.most_common(40))
    print(Counter(pair.split("=")[1] for pair in pairs).most_common(60))
    if "--write" in sys.argv[1:]:
        dt.save(types)
        od.set_types(pairs)


if __name__ == "__main__":
    main()
