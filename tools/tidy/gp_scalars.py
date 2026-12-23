#!/usr/bin/env python3
"""
Give small-data globals their real type.

  python3 tools/tidy/gp_scalars.py                  # dry run: show counts
  python3 tools/tidy/gp_scalars.py --write [FILE...]
  python3 tools/tidy/gp_scalars.py --list  [FILE...]
  python3 tools/tidy/gp_scalars.py --arrays [--write] [FILE...]   # tables and vectors in place of single values

`extern short x;` read only as `*(float *)&x` is a trick: at -G2 a 2-byte global is reached through $gp. SDATA() reaches
it the same way with its real type, so it becomes `extern float x SDATA(x);` and plain `x`. Only a global the file
uses through one cast type converts. --write bisects each file with fake_bases.check, and globals that
stop matching stay as they were. --arrays does the same for `(int *)&x` (a table: `extern int x[N] SDATA(x);`, N from
the size of its data block) and for a bare `&x` of 16 bytes of floats (a Vec4). Version fragments follow. Run tools/gate_loop.py afterwards.
"""
import collections
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(1, str(Path(__file__).resolve().parents[1]))
import fake_bases as fb  # noqa: E402
import data_in_c  # noqa: E402
import overlay_data  # noqa: E402
import prune_externs as pe  # noqa: E402

ROOT = fb.ROOT
DECLARATION = re.compile(r"^extern\s+short\s+(\w+)\s*;[ \t]*$", re.M)
TRICK_NOTE = re.compile(r"^(\s*/\*\s*)(?:SDA\b[^:*]*|declared small[^:*]*)(?::\s*)?(.*?)\s*\*/$")


TYPE = r"(?:unsigned\s+)?\w+(?:\s*\*)?"
SAME = {"s32": "int", "f32": "float", "u32": "unsigned int", "unsigned": "unsigned int", "s8": "signed char",
        "u8": "unsigned char", "u16": "unsigned short", "s16": "short"}


def cast_form(name):
    return re.compile(rf"\*\s*\(\s*({TYPE})\s*\*\s*\)\s*&\s*{name}\b(?!\s*[\[.])")


def address_form(name):
    """`(int *)&x`, not inside `*(int *)&x` and not indexed: x[1] would need x to be an array."""
    return re.compile(rf"(?<![*\w])(?<!\*\s)\(\s*({TYPE})\s*\*\s*\)\s*&\s*{name}\b(?!\s*[\[.])(?!\s*\)\s*\[)")


def same_type(spelling):
    words = " ".join(spelling.split())
    return SAME.get(words, words)


def live_note(note):
    """A trailing comment, without the part about the short trick: `SDATA()` now says that."""
    m = TRICK_NOTE.match(note)
    if not m:
        return note
    return f"{m.group(1)}{m.group(2)} */" if m.group(2) else ""


def candidates(text, fragments=""):
    """{name: type} for globals whose every use is one cast type."""
    code = pe.without_comments(text)
    extra = pe.without_comments(fragments)
    found = {}
    for name in sorted(set(DECLARATION.findall(code))):
        all_uses = len(re.findall(rf"\b{name}\b", code)) + len(re.findall(rf"\b{name}\b", extra))
        declared = len(re.findall(rf"^\s*extern\b[^;\n]*\b{name}\b[^;\n]*;", code, re.M))
        casts = cast_form(name).findall(code) + cast_form(name).findall(extra)
        addresses = address_form(name).findall(code) + address_form(name).findall(extra)
        spellings = casts + addresses
        kinds = {same_type(s) for s in spellings}
        # An array of bytes has no one element type, so `(char *)&x` alone says nothing.
        if not casts and kinds & {"char", "unsigned char", "signed char"}:
            continue
        if spellings and len(spellings) == all_uses - declared and len(kinds) == 1:
            found[name] = " ".join(spellings[0].split())
    return found


def block_sizes():
    """{label: (its block's size, whether all its words are floats)}, of the levels and the executable."""
    out = {}
    table = overlay_data.rows()
    for level in range(overlay_data.NUM_LEVELS):
        here = [label for label, _, _ in table if overlay_data.level_of(label) == level]
        for label, raw in overlay_data.pieces(level, here).items():
            words = [raw[k:k + 4] for k in range(0, len(raw), 4)]
            out[label] = (len(raw), len(raw) % 4 == 0 and all(overlay_data.float_literal(w) for w in words))
    for label, block in data_in_c.all_blocks().items():
        try:
            words = [int(word, 0) for word in (data_in_c.parse(block) or (None, ()))[1]]
        except ValueError:
            continue
        out[label] = (4 * len(words), all(overlay_data.float_literal(w.to_bytes(4, "little")) for w in words))
    return out


def array_candidates(text, others, aliases, sizes):
    """{name: (type, count)}: count None for one Vec4. Only names that every use reaches through one kind of address."""
    found = {}
    code = pe.COMMENT_OR_STRING.sub(lambda m: " " * len(m.group(0)), text + "\n" + others)
    for name in dict.fromkeys(DECLARATION.findall(re.sub(r"/\*[^\n]*?\*/", "", text))):
        size, floats = sizes.get(address_name(name, aliases), (0, False))
        uses = len(re.findall(rf"\b{name}\b", code)) - len(re.findall(rf"\bextern\s+short\s+{name}\s*;", code))
        table = re.findall(rf"(?<![*\w)])\(\s*({TYPE})\s*\*\s*\)\s*&\s*{name}\b(?!\s*[\[.])", code)
        bare = re.findall(rf"(?<![)&\w])\s*&\s*{name}\b(?!\s*[\[.+])", code)
        kinds = {SAME.get(t, t) for t in table}
        if table and len(table) == uses and len(kinds) == 1:
            typ = kinds.pop()
            width = 4 if typ.endswith("*") or typ in ("int", "float", "unsigned int") else 2 if "short" in typ else 1
            found[name] = (typ, max(1, size // width))
        elif bare and len(bare) == uses and floats and size == 16:
            found[name] = ("Vec4", None)
    return found


def convert_array(text, name, kind, symbol, declare=True):
    typ, count = kind
    if declare:
        array = "" if count is None else f"[{count}]"
        space = "" if typ.endswith("*") else " "
        text = re.sub(rf"^extern\s+short\s+{name}\s*;([ \t]*/\*[^\n]*?\*/)?[ \t]*$",
                      lambda m: f"extern {typ}{space}{name}{array} SDATA({name});{live_note(m.group(1) or '')}", text, flags=re.M)
    if count is None:
        return text
    text = re.sub(rf"\(\s*\(\s*{TYPE}\s*\*\s*\)\s*&\s*{name}\s*\)(?=\s*\[)", name, text)
    return re.sub(rf"\(\s*{TYPE}\s*\*\s*\)\s*&\s*{name}\b", name, text)


def address_name(name, aliases):
    if re.fullmatch(r"D_(?:L\d+_)?[0-9A-Fa-f]+", name):
        return name
    symbols = [a for a in aliases.get(name, ()) if re.fullmatch(r"D_(?:L\d+_)?[0-9A-Fa-f]+", a)]
    return symbols[0] if len(symbols) == 1 else None


def convert(text, name, typ, symbol, declare=True):
    if declare:
        def declaration(m):
            space = "" if typ.endswith("*") else " "
            return f"extern {typ}{space}{name} SDATA({name});{live_note(m.group(1) or '')}"
        text = re.sub(rf"^extern\s+short\s+{name}\s*;([ \t]*/\*[^\n]*?\*/)?[ \t]*$", declaration, text, flags=re.M)
    text = address_form(name).sub(f"&{name}", text)
    return re.sub(rf"\(\s*{name}\s*\)(?=\s*(?:\+\+|--))", name, cast_form(name).sub(name, text))


def apply(text, chosen, aliases, declare=True):
    for name, typ in chosen.items():
        symbol = address_name(name, aliases)
        if symbol:
            text = (convert_array if isinstance(typ, tuple) else convert)(text, name, typ, symbol, declare)
    return text


def land(rel, aliases, sizes=None):
    path = ROOT / rel
    original = path.read_text(errors="surrogateescape")
    fragments = fb.fragments_of(rel)
    others = "\n".join(f.read_text(errors="replace") for f in fragments)
    found = array_candidates(original, others, aliases, sizes) if sizes else candidates(original, others)
    found = {n: t for n, t in found.items() if address_name(n, aliases)}
    if not found:
        return 0, 0

    def passes(group):
        path.write_text(apply(original, {n: found[n] for n in group}, aliases), errors="surrogateescape")
        bad, _, failed = fb.check(rel)
        return not bad and not failed
    chosen = {n: found[n] for n in fb.accepted_functions(set(found), passes)}
    path.write_text(apply(original, chosen, aliases), errors="surrogateescape")
    for fragment in fragments:
        text = fragment.read_text(errors="surrogateescape")
        new = apply(text, chosen, aliases, declare=False)
        if new != text:
            fragment.write_text(new, errors="surrogateescape")
    return len(chosen), len(found)


def main():
    args = sys.argv[1:]
    write, listing = "--write" in args, "--list" in args
    paths = [a for a in args if not a.startswith("--")]
    if not paths:
        out = subprocess.run(["git", "ls-files", "src/overlays/*.c", "src/game/*.c", "src/core/*.c"], cwd=ROOT, capture_output=True, text=True).stdout
        paths = out.split()
    aliases = pe.load_aliases()
    totals = collections.Counter()
    sizes = block_sizes() if "--arrays" in args else None
    for rel in paths:
        if write:
            done, total = land(rel, aliases, sizes)
            if total:
                print(f"{rel}: {done}/{total}", flush=True)
            totals["converted"] += done
            totals["tried"] += total
        else:
            text = (ROOT / rel).read_text(errors="surrogateescape")
            others = "\n".join(f.read_text(errors="replace") for f in fb.fragments_of(rel))
            found = array_candidates(text, others, aliases, sizes) if sizes else candidates(text, others)
            found = {n: t for n, t in found.items() if address_name(n, aliases)}
            totals["globals"] += len(found)
            if listing and found:
                print(f"{rel}: {found if sizes else len(found)}")
    print(dict(totals))


if __name__ == "__main__":
    main()
