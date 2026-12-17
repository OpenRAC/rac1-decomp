#!/usr/bin/env python3
"""
Write counts, timers, sizes, indexes and ids in decimal (docs/contributing/refactor.md, "Numbers").

  python3 tools/tidy/decimal_numbers.py            # dry run: show counts
  python3 tools/tidy/decimal_numbers.py --write
  python3 tools/tidy/decimal_numbers.py --list     # show the sites

`scale_ticks(0x3C)` becomes `scale_ticks(60)`. A number below 0x80000000 has the same value and the same type in hex
and in decimal, so the bytes do not change. Every file is checked for that: its tokens must be equal before and after,
apart from how a number is written.

These stay in hex, as the guide asks:
- masks and flags: next to & | ^ ~, shifted, compared with a masked value, or stored in something named like flags
- offsets: next to + or -, the arguments of a macro in capitals (STRUCT_OFFSET), and indexes such as `moby[0x20]`,
  which are nearly always a struct offset that still needs a field
- preprocessor lines, numbers above 0xFFF (addresses, packed colours, text ids, which need a name), and round numbers
  that look like flags (0x400)
- arguments of functions that take a collision mask or a hardware register
- src/core outside array sizes: it talks to the hardware, and its numbers are registers and command codes
- headers outside array sizes: their enums are looked up by the hex value
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import prune_externs as pe  # noqa: E402

ROOT = pe.ROOT
SKIP = ("src/libgcc", "src/data")
MAX = 0xFFF
TOKEN = re.compile(r'/\*.*?\*/|//[^\n]*|^[ \t]*#(?:[^\n\\]|\\.|\\\n)*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\''
                   r"|(?:0[xX][0-9a-fA-F]+[uUlL]*|\.?[0-9](?:[eE][+-]|[\w.])*)|[A-Za-z_]\w*"
                   r"|<<=|>>=|->|\+\+|--|<<|>>|&&|\|\||[-+*/%&|^=!<>]=|\s+|.", re.S | re.M)
HEX = re.compile(r"0[xX]([0-9a-fA-F]+)([uUlL]*)\Z")
BITWISE = {"&", "|", "^", "~", "&=", "|=", "^="}
COMPARE = {"==", "!="}
FLAG_NAME = re.compile(r"flag|mask|bits|held|pressed|released|addr|color|colour|rgba|coll_mode", re.I)
HARDWARE_CALL = re.compile(r"register|flag|mask|bits|^coll_|coll_line|dma", re.I)
CAPS = re.compile(r"[A-Z][A-Z0-9_]+\Z")


def tokens(text):
    return [m.group(0) for m in TOKEN.finditer(text)]


def is_code(token):
    return not (token.isspace() or token.startswith(("/*", "//")) or token.lstrip().startswith("#"))


def same_numbers(token):
    """A token with a whole number replaced by its value, to compare two spellings."""
    if HEX.match(token) or re.match(r"(?:0|[1-9][0-9]*)[uUlL]*\Z", token):
        digits = token.rstrip("uUlL")
        return (int(digits, 0), token[len(digits):])
    return token


def is_declaration(code, bracket):
    """Whether the [ at code[bracket] is in `type name[...]`, also behind another [...] of the same name."""
    j = bracket - 1
    while j > 0 and code[j] == "]":
        while j > 0 and code[j] != "[":
            j -= 1
        j -= 1
    name, kind = code[j], code[j - 1] if j > 0 else ""
    return bool(re.match(r"[A-Za-z_]", name) and re.match(r"[A-Za-z_]", kind)
                and kind not in ("return", "sizeof", "case", "else", "goto"))


def keeps_hex(code, i, opener, only_sizes):
    """Whether the hex number code[i] is a mask, an offset or a hardware value. opener is the open bracket around it."""
    value = int(HEX.match(code[i]).group(1), 16)
    before = code[i - 1] if i else ""
    after = code[i + 1] if i + 1 < len(code) else ""
    if before == "[" and after == "]" and is_declaration(code, i - 1):
        return False
    if value > MAX or (opener >= 0 and code[opener] == "["):
        return True
    if only_sizes:
        return True
    if before in BITWISE or after in BITWISE or after in ("<<", ">>") or before in ("+", "-") or after in ("+", "-"):
        return True
    if value > 0xFF and bin(value).count("1") <= 2:
        return True
    if opener > 0 and code[opener] == "(" and (CAPS.match(code[opener - 1]) or HARDWARE_CALL.search(code[opener - 1])):
        return True
    if before in COMPARE or before in ("=", "case"):
        # The other side of a comparison or assignment, back to the start of its expression.
        j, depth, left = i - 2, 0, []
        while j >= 0 and len(left) < 60:
            t = code[j]
            if t in ")]":
                depth += 1
            elif t in "([":
                if depth == 0:
                    break
                depth -= 1
            elif depth == 0 and t in (";", "{", "}", ",", "&&", "||", "?", ":", "return"):
                break
            left.append(t)
            j -= 1
        if any(FLAG_NAME.search(t) for t in left):
            return True
        # `(x & 0xC0) == 0x40`. An & behind a name or a bracket has two sides; any other takes an address.
        left.reverse()
        for k in range(1, len(left)):
            if left[k] == "&" and re.match(r"[\w\])]", left[k - 1][-1]):
                if not (left[k - 1] == ")" and re.match(r"[A-Za-z_(]", left[k + 1][0] if k + 1 < len(left) else "")
                        and "*" in left[max(0, k - 3):k]):
                    return True
    return False


def rewrite(text, only_sizes=False):
    """(new text, the numbers changed as (offset, old, new))."""
    parts = tokens(text)
    places = [k for k, t in enumerate(parts) if is_code(t)]
    code = [parts[k] for k in places]
    changed, stack, position = [], [], []
    at = 0
    for part in parts:
        position.append(at)
        at += len(part)
    for i, token in enumerate(code):
        if token in ("(", "[", "{"):
            stack.append(i)
        elif token in (")", "]", "}"):
            if stack:
                stack.pop()
        elif HEX.match(token) and not keeps_hex(code, i, stack[-1] if stack else -1, only_sizes):
            m = HEX.match(token)
            new = str(int(m.group(1), 16)) + m.group(2)
            parts[places[i]] = new
            changed.append((position[places[i]], token, new))
    new_text = "".join(parts)
    if [same_numbers(t) for t in tokens(new_text)] != [same_numbers(t) for t in tokens(text)]:
        raise ValueError("the tokens are not the same")
    return new_text, changed


def main():
    write, show = "--write" in sys.argv, "--list" in sys.argv
    total = files = 0
    for path in sorted([*(ROOT / "src").rglob("*.c"), *(ROOT / "include").rglob("*.h")]):
        name = path.relative_to(ROOT).as_posix()
        if name.startswith(SKIP):
            continue
        text = path.read_bytes().decode("utf-8", "surrogateescape")
        new, changed = rewrite(text, only_sizes="/core/" in name or name.startswith("include/"))
        if not changed:
            continue
        files += 1
        total += len(changed)
        if show:
            for at, old, value in changed:
                line = text.count("\n", 0, at) + 1
                print(f"{name}:{line}: {old} -> {value}: {text.splitlines()[line - 1].strip()[:110]}")
        if write:
            path.write_bytes(new.encode("utf-8", "surrogateescape"))
    print(f"{'changed' if write else 'would change'} {total} numbers in {files} files")


if __name__ == "__main__":
    main()
