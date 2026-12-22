#!/usr/bin/env python3
"""
Use a name instead of a number for the game's text ids.

  python3 tools/tidy/text_ids.py            # dry run: show counts
  python3 tools/tidy/text_ids.py --write
  python3 tools/tidy/text_ids.py --list     # show the sites

`msg_string(0x524F)` becomes `msg_string(TEXT_CONTINUE_CROSS)`. The names are in include/enums/text_id.h. An enum
member has the same value and type as the number, so the bytes do not change.

Two kinds of number are rewritten: one inside the argument of a function that takes a text id, and any other hex
number in the range of the menu texts. The files in NOT_TEXT use numbers in that range for other things.

The versions number many texts differently, so a file under src/versions/<K> is read with that version's numbers.
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import prune_externs as pe  # noqa: E402

ROOT = pe.ROOT
HEADER = ROOT / "include/enums/text_id.h"
INCLUDE = '#include "enums/text_id.h"'
CALL = re.compile(r"\b(?:msg_string\w*|[Hh]elp_[Rr]equest\w*|push_help_history\w*|queue_dialogue_message\w*"
                  r"|find_help_entry\w*|TEXT|MSGS|func_001FE540\w*)\(|\btry_set_help_message\w*\([^,()]*,")
NUMBER = re.compile(r"\b(?:0x[0-9A-Fa-f]+|\d{4,5})\b")
MENU_TEXT = re.compile(r"\b0x(?:4E[2-9A-F]|4F[0-9A-F]|5[0-4][0-9A-F])[0-9A-F]\b")
# 0x5000 is a pair of moby flags, 0x4FFF a colour and 0x5353 a list of GS registers.
NOT_TEXT_VALUES = {0x4FFF, 0x5000, 0x5353}
NOT_TEXT = ("render/framebuf", "shared/fast_vector_math", "system/pad")
# The order of the numbers in the header's TEXT_ID(...).
VERSIONS = ("pal", "pal_v1", "us", "jp")


def names(version="pal"):
    """Text id to name in one version, from the header."""
    found = {}
    for m in re.finditer(r"^    (\w+) =\s+(?:TEXT_ID\(([^)]*)\)|(\d+))", HEADER.read_text(), re.M):
        number = m.group(3) or m.group(2).split(",")[VERSIONS.index(version)].strip()
        if number.isdigit():
            found[int(number)] = m.group(1)
    return found


def masked(text):
    """The text with comments and strings blanked out, at the same length."""
    return re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"', lambda m: re.sub(r"[^\n]", " ", m.group()), text,
                  flags=re.S)


def argument_end(code, start):
    """Where the argument that begins at start ends."""
    depth = 0
    for i in range(start, len(code)):
        if code[i] in "([":
            depth += 1
        elif code[i] in ")]":
            if depth == 0:
                return i
            depth -= 1
        elif code[i] == "," and depth == 0:
            return i
    return len(code)


def rewrite(text, known, menu_texts=True):
    """(new text, the sites changed as (offset, old, new))."""
    code = masked(text)
    found = {}
    for call in CALL.finditer(code):
        for m in NUMBER.finditer(code, call.end(), argument_end(code, call.end())):
            found[m.start()] = m.group()
    if menu_texts:
        for m in MENU_TEXT.finditer(code):
            found[m.start()] = m.group()
    sites = []
    for at, old in sorted(found.items()):
        value = int(old, 0)
        if value in known and value not in NOT_TEXT_VALUES:
            sites.append((at, old, known[value]))
    for at, old, new in reversed(sites):
        text = text[:at] + new + text[at + len(old):]
    return text, sites


def add_include(text):
    """The text with the header included: in order among the enums, else before the first quoted include."""
    if INCLUDE in text:
        return text
    includes = list(re.finditer(r'^#include "[^"\n]+"$', text, re.M))
    for m in includes:
        if m.group() > INCLUDE:
            return text[:m.start()] + INCLUDE + "\n" + text[m.start():]
    if includes:
        return text[:includes[-1].end()] + "\n" + INCLUDE + text[includes[-1].end():]
    raise ValueError("no include to put text_id.h next to")


def main():
    write, show = "--write" in sys.argv, "--list" in sys.argv
    known = {version: names(version) for version in VERSIONS}
    # US and PAL v1.00 share this folder: only a number that is the same text in both.
    known["us_pal_v1"] = {n: text for n, text in known["us"].items() if known["pal_v1"].get(n) == text}
    total = files = 0
    for path in sorted((ROOT / "src").rglob("*.c")):
        name = path.relative_to(ROOT).as_posix()
        version = name.split("/")[2] if name.startswith("src/versions/") else "pal"
        text = path.read_text(errors="surrogateescape")
        new, sites = rewrite(text, known[version], menu_texts=not any(part in name for part in NOT_TEXT))
        if not sites:
            continue
        files += 1
        total += len(sites)
        if show:
            for at, old, value in sites:
                print(f"{name}:{text.count(chr(10), 0, at) + 1}: {old} -> {value}")
        if write:
            # A version's function is compiled inside the shared file, which has the include.
            path.write_text(new if version != "pal" else add_include(new), errors="surrogateescape")
    print(f"{'changed' if write else 'would change'} {total} text ids in {files} files")


if __name__ == "__main__":
    main()
