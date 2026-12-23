#!/usr/bin/env python3
"""
Give the executable's data blocks the type that the code says they have (as level_data_types.py for the levels).

  python3 tools/tidy/data_view_types.py            # dry run: show what fits
  python3 tools/tidy/data_view_types.py --why      # and list each block with its evidence
  python3 tools/tidy/data_view_types.py --write

data_evidence.py says what counts as evidence. A block stays as it is when its bytes do not fit the type, because then the
code's view is not the whole story. Types have no bytes, but build the executable afterwards: tools/build_sn.sh.
"""
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools/tidy"))
import data_evidence as ev  # noqa: E402
import data_in_c as d  # noqa: E402
import data_types as dt  # noqa: E402

UNTYPED = ("u32", "u16", "u8")
REFERENCE = re.compile(r"\(u32\)ref_(\w+?_([0-9A-F]+))(?: \+ (\w+))?")


def linked(words):
    """The bytes of a block, with the address of each symbol it points at."""
    out = bytearray()
    for word in words:
        m = REFERENCE.fullmatch(word)
        value = int(m.group(2), 16) + int(m.group(3) or "0", 0) if m else int(word, 0)
        out += (value & 0xFFFFFFFF).to_bytes(4, "little")
    return bytes(out)


def main():
    names, types, layouts = d.readable_names(), dt.load(), ev.Layouts()
    declared = ev.declarations({name: address for address, name in names.items()})
    words = {label: d.as_words(*d.parse(body)) for label, body in d.all_blocks().items() if d.parse(body)}
    table = d.rows()
    raw = {label: linked(words[label]) for label, _, _ in table if words[label]}
    labels, ops = defaultdict(set), {}
    for label, found in ev.executable_ops().items():
        if label.startswith("D_") and "_L" not in label:
            labels[d.address(label)].add(label)
            ops[d.address(label)] = found
    for label in declared:
        if re.fullmatch(r"D_[0-9A-F]{8}", label):
            labels[d.address(label)].add(label)
    functions = {d.address(address): name for name, address in ev.function_names()}
    found = ev.types_of(raw, labels, ops, declared, functions, layouts)
    pairs, refused, reasons = [], Counter(), Counter()
    for label, element, _ in table:
        if element not in UNTYPED or label not in found:
            continue
        typ, array, why, inside = found[label]
        typ = layouts.name(typ)
        learned = layouts.of(typ)
        problem = "no layout" if not learned else ev.problem_with(label, raw[label], typ, learned, array, inside)
        if not problem:
            try:
                if not d.alignment_allows(label, len(words[label]), learned[1]):
                    raise ValueError("not on 8 bytes")
                d.render_typed(words[label], learned[2], learned[1])
            except ValueError as error:
                problem = str(error)
        if problem:
            refused[re.sub(r"0x\w+|\d+", "N", problem)] += 1
        else:
            types[typ] = learned
            pairs.append(f"{label}={typ}")
            reasons[why.split()[0]] += 1
        if "--why" in sys.argv[1:]:
            print(f"{'NO ' if problem else ''}{label}\t{names.get(label)}\t{typ}\t{len(raw[label])}\t{why}\t{problem or ''}")
    print(f"{len(pairs)} blocks fit: {dict(reasons)}")
    print("stay as they are:", dict(refused))
    print(Counter(p.split("=")[1] for p in pairs).most_common(60))
    if "--write" in sys.argv[1:]:
        dt.save(types)
        d.set_types(pairs)


if __name__ == "__main__":
    main()
