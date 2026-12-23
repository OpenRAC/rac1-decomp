#!/usr/bin/env python3
"""
Check the contents list at the top of the big source files.

  python3 tools/check_sections.py           every list is right, every big file has one
  python3 tools/check_sections.py --write   make the lists from the dividers in the files

A group of functions begins with a divider, "/* ---- Water ---- */". The first comment of the file lists them in the
order of the file, each with the name of its first function:

  In this file, in order:
    Water: water_update

A group with only types or data has no line. The lists hold no line numbers, because those go stale.
"""
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import srcnames  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
BIG = 1500
TITLE = "In this file, in order:"
DIVIDER = re.compile(r"^/\* -{4} (.+?) -{4}(?: \*/)?$")
DIVIDER_START = re.compile(r"^/\* ?-{4}")
STUB = re.compile(r"^(?:INCLUDE_ASM|ASM_FUNC|PREBUILT_ASM)\s*\([^,]*,\s*(\w+)\)")
CALL = re.compile(r"(\w+)\s*\(")
NOT_CODE = re.compile(r"^(?:extern|typedef|\}|\s)")
# GCC's own sources, kept as they came.
SKIP = ("src/data/", "src/libgcc/", "src/versions/")


def code_only(text):
    """TEXT without its comments and preprocessor lines. The other lines stay where they are."""
    def blank(m):
        return "\n" * m.group(0).count("\n")

    text = re.sub(r"/\*.*?\*/", blank, text, flags=re.S)
    return re.sub(r"^[ \t]*#(?:.*\\\n)*.*$", blank, text, flags=re.M)


def functions(text):
    """(line, name) of each function that TEXT defines, also of those that are assembly."""
    lines = code_only(text).split("\n")
    found = []
    i = 0
    while i < len(lines):
        stub = STUB.match(lines[i])
        if stub:
            found.append((i, stub.group(1)))
        elif lines[i] and not NOT_CODE.match(lines[i]):
            end = i
            while end < len(lines) - 1 and not re.search(r"[;{]", lines[end]) and lines[end]:
                end += 1
            head = " ".join(lines[i:end + 1])
            name = CALL.search(re.sub(r"__attribute__\s*\(\(.*?\)\)", "", head))
            if name and "{" in head and "=" not in head.split("{")[0]:
                found.append((i, name.group(1)))
                # Labels stand at the start of a line too, so go on behind the body.
                while end < len(lines) - 1 and not lines[end].rstrip().endswith("}") or lines[end][:1].isspace():
                    end += 1
            i = end
        i += 1
    return found


def shown(name, readable):
    """A readable NAME for a function that is defined by its address name."""
    return readable.get(re.sub(r"_r\d*$", "", name), name)


def groups(text, readable):
    """(title, name of the first function) of each group in TEXT, and what is wrong with the dividers."""
    marks, wrong = [], []
    for n, line in enumerate(text.split("\n")):
        divider = DIVIDER.match(line)
        if divider:
            marks.append((n, divider.group(1)))
        elif DIVIDER_START.match(line):
            wrong.append(f"write this divider as /* ---- Name ---- */: {line}")
    defined = functions(text)
    if marks and defined and defined[0][0] < marks[0][0]:
        wrong.append(f"no divider before the first function, {defined[0][1]}")
    out = []
    for (start, title), end in zip(marks, [m[0] for m in marks[1:]] + [len(text)]):
        inside = [name for line, name in defined if start < line < end]
        if inside:
            out.append((title, shown(inside[0], readable)))
    return out, wrong


def first_comment(text):
    """Start and end of the first comment of TEXT, or None."""
    m = re.search(r"^/\*.*?\*/", text, re.S | re.M)
    return m.span() if m else None


def listed(text):
    """The (title, name) lines in the first comment of TEXT, or None if it has no list."""
    span = first_comment(text)
    comment = text[slice(*span)] if span else ""
    if TITLE not in comment:
        return None
    out = []
    for line in comment.split(TITLE, 1)[1].split("\n")[1:]:
        line = re.sub(r"^\s*\*(?!/)|\s*\*/\s*$", "", line).strip()
        if ": " not in line:
            break
        out.append(tuple(line.rsplit(": ", 1)))
    return out


def problems(text, readable, need_list=True):
    have = listed(text)
    if have is None:
        return ["no contents list in the first comment"] if need_list else []
    want, wrong = groups(text, readable)
    if have != want:
        for title, name in have:
            if (title, name) not in want:
                wrong.append(f"in the list, but not in the file: {title}: {name}")
        for title, name in want:
            if (title, name) not in have:
                wrong.append(f"in the file, but not in the list: {title}: {name}")
        if len(wrong) == 0:
            wrong.append("the list is not in the order of the file")
    return wrong


def write(text, readable):
    """TEXT with its contents list made new, at the end of the first comment if there is none yet."""
    want, _ = groups(text, readable)
    span = first_comment(text)
    if not want or not span:
        return text
    comment = text[slice(*span)]
    stars = comment.startswith("/*\n")
    pad = " * " if stars else "   "
    rows = [pad + TITLE] + [f"{pad}  {title}: {name}" for title, name in want]
    if TITLE in comment:
        head, rest = comment.split(TITLE, 1)
        head = head[:head.rfind("\n") + 1]
        rest = rest.split("\n")[1:]
        while rest and ": " in rest[0]:
            closed = rest[0].rstrip().endswith("*/")
            rest = rest[1:]
            if closed:
                rest = ["*/"] + rest
                break
        if rest == ["*/"]:
            comment = head + "\n".join(rows) + " */"
        else:
            comment = head + "\n".join(rows + rest)
    else:
        body = re.sub(r"\s*\*/$", "", comment)
        end = "\n */" if stars else " */"
        comment = body + "\n" + pad.rstrip() + "\n" + "\n".join(rows) + end
    return text[:span[0]] + comment + text[span[1]:]


def sources():
    out = subprocess.run(["git", "ls-files", "src/*.c"], cwd=ROOT, capture_output=True, text=True, check=True).stdout
    return [p for p in out.splitlines() if not p.startswith(SKIP) and (ROOT / p).exists()]


def main():
    readable = {address: name for name, address in srcnames._table()[1].items()}
    lists, bad = 0, 0
    for rel in sources():
        path = ROOT / rel
        text = path.read_text(errors="surrogateescape")
        big = text.count("\n") > BIG
        if not big and TITLE not in text:
            continue
        if "--write" in sys.argv[1:]:
            new = write(text, readable)
            if new != text:
                path.write_text(new, errors="surrogateescape")
                text = new
        lists += 1
        for problem in problems(text, readable, big):
            print(f"{rel}: {problem}")
            bad += 1
    if bad:
        sys.exit(f"*** {bad} problem(s) in contents lists; tools/check_sections.py --write makes them new")
    print(f"{lists} contents lists: every group and its first function is there, in order")


if __name__ == "__main__":
    main()
