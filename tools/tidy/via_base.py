#!/usr/bin/env python3
"""
Name what a base address reaches: `hero_globals_base + 0xE1D` becomes `VIA_BASE(g_hero)`.

  python3 tools/tidy/via_base.py             # dry run: show counts
  python3 tools/tidy/via_base.py --write
  python3 tools/tidy/via_base.py --check     # every row of the header is the address of its global

tools/tidy/fake_bases.py replaces a base with the real global wherever the function still matches. The bases that are
left are needed, so this only names them. include/via_base.h has one row for each global that is reached this way. The
tool adds the rows that are missing. A base with an offset that is not the start of a named global stays as it is.
"""
import re
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import fake_bases as fb  # noqa: E402

ROOT = fb.ROOT
HEADER = ROOT / "include/via_base.h"
MARK = "/* Rows: tools/tidy/via_base.py */\n"
ROW = re.compile(r"^#define VIA_BASE_(\w+)\s+\((\w+) \+ (0x[0-9A-F]+)\)$", re.M)


def rows(text):
    """{(base, offset): global} of the header."""
    return {(m[2], int(m[3], 16)): m[1] for m in ROW.finditer(text)}


def rewrite(text, bases, targets, known, counts=None):
    """text with every base that lands on a named global spelled VIA_BASE(name). Adds the new rows to known."""
    readable = {address: name for name, address in bases.items() if not name.startswith("D_")}
    masked = fb.pe.COMMENT_OR_STRING.sub(lambda m: re.sub(r"[^\n]", " ", m.group(0)), text)
    out, last = [], 0
    for start, end, address in fb.base_sites(masked, bases):
        name = targets.get(address)
        base = readable[bases[re.match(r"\w+", text[start:end])[0]]]
        row = (base, address - bases[base])
        line = text[text.rfind("\n", 0, text.rfind("\n", 0, start)) + 1:start]
        if "KEPT:" in line:
            continue
        if not name or (row not in known and name in known.values()):
            continue  # one name cannot stand for two bases
        known[row] = name
        before = text[last:start]
        if before.endswith("(char *)&"):  # the base is an array, so `&base` is the same address
            before = before[:-1]
        out += [before, f"VIA_BASE({name})"]
        last = end
        if counts is not None:
            counts[name] += 1
    new = "".join(out) + text[last:]
    # `(Hero *)((char *)VIA_BASE(g_hero))` needs only the outer cast.
    return re.sub(r"\*\)\((?:\(char \*\))?(VIA_BASE\(\w+\))\)", r"*)\1", new)


def expand(text, known):
    """The opposite of rewrite, for the test."""
    back = {name: f"{base} + 0x{offset:X}" for (base, offset), name in known.items()}
    return re.sub(r"\bVIA_BASE\((\w+)\)", lambda m: back[m[1]], text)


def table(known):
    width = max(len(n) for n in known.values()) + 1
    return "".join(f"#define VIA_BASE_{name:<{width}}({base} + 0x{offset:X})\n"
                   for (base, offset), name in sorted(known.items(), key=lambda r: (r[0][0], r[0][1])))


def wrong_rows(known, bases, targets):
    return [name for (base, offset), name in known.items() if targets.get(bases.get(base, -1) + offset) != name]


def main(argv):
    bases, targets = fb.symbols()
    head = HEADER.read_text()
    known = rows(head)
    if "--check" in argv:
        bad = wrong_rows(known, bases, targets)
        print("\n".join(f"*** VIA_BASE_{n} is not the address of {n}" for n in bad) or f"{len(known)} base rows checked")
        return bool(bad)
    counts, files = Counter(), 0
    for path in sorted((ROOT / "src").rglob("*.c")):
        text = path.read_text(errors="surrogateescape")
        new = rewrite(text, bases, targets, known, counts)
        if new != text:
            files += 1
            if "--write" in argv:
                path.write_text(new, errors="surrogateescape")
    if "--write" in argv:
        HEADER.write_text(head[:head.index(MARK)] + MARK + table(known) + "\n#endif /* VIA_BASE_H */\n")
    print(f"{sum(counts.values())} addresses in {files} files, {len(known)} globals")
    print(", ".join(f"{n} {c}" for n, c in counts.most_common(12)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
