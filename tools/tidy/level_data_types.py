#!/usr/bin/env python3
"""
Give the levels' data blocks the type the code already reads them as (as data_view_types.py for the executable).

  python3 tools/tidy/level_data_types.py            # dry run: show what fits
  python3 tools/tidy/level_data_types.py --write

If every declaration of a block in the level code says the same type, the block takes it. A `char` or `u32` view says
nothing about the shape, so it does not count. A block that is not whole records of the type, or holds bytes that a field
cannot hold, stays as it is. Types have no bytes; `tools/overlay_data.py verify` compares every block afterwards.
"""
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/tidy"))
import data_types as dt  # noqa: E402
import data_view_types as views  # noqa: E402
import overlay_data as od  # noqa: E402

UNTYPED = ("u32", "u16", "u8")


def main():
    found, names, types, cache = views.views(), od.readable_names(), dt.load(), {}
    headers = views.shared_headers()
    pairs, refused, raws = [], Counter(), {}
    table = od.rows()
    for label, element, _ in table:
        if element not in UNTYPED:
            continue
        typ = views.chosen_type(found.get(label, Counter()) + found.get(names.get(label, ""), Counter()))
        if not typ:
            continue
        typ = "float" if typ == "f32" else typ
        learned = views.layout(typ, headers, cache)
        if not learned:
            refused["no layout"] += 1
            continue
        level = od.level_of(label)
        if level not in raws:
            raws[level] = od.pieces(level, [row[0] for row in table if od.level_of(row[0]) == level])
        try:
            od.typed_values(typ, od.address(label), raws[level][label], {**types, typ: learned})
        except ValueError as problem:
            refused[re.sub(r"^.*?'s |^\d+ ", "", str(problem))] += 1
            continue
        if typ not in od.SIZE:
            types[typ] = learned
        pairs.append(f"{label}={typ}")
    print(f"{len(pairs)} blocks fit; {dict(refused)}")
    print(Counter(pair.split("=")[1] for pair in pairs).most_common(20))
    if "--write" in sys.argv[1:]:
        dt.save(types)
        od.set_types(pairs)


if __name__ == "__main__":
    main()
