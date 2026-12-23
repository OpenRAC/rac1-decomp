#!/usr/bin/env python3
"""
Use one declaration, and the real name, for data that a file declares two or more times under several names.

  bash tools/docker/run.sh python tools/tidy/real_data_names.py                      # dry run: what would go
  bash tools/docker/run.sh python tools/tidy/real_data_names.py --write [FILE...]
  bash tools/docker/run.sh python tools/tidy/real_data_names.py --write --casts 3    # at most 3 more casts than before

`extern Hero g_hero_r __asm__("D_0013F450");` is g_hero. Most of these exist because the file's plain declaration comes
later, or gives the symbol another type. The tool tries each of the file's declarations of the symbol as the only one,
at the place of the first, and writes the uses of the others with its type: `name`, `&name`, `name[0]`, or a cast.
It takes the choice with the fewest casts that leaves the compiler's output the same text in every version
(tools/tidy/real_names.py has the check). If not all the names of a symbol can go, it takes out those that can.
"""
import collections
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import move_externs as me  # noqa: E402
import move_protos as mp  # noqa: E402
import prune_externs as pe  # noqa: E402
import real_names as rn  # noqa: E402

LABEL = re.compile(r'\s*__asm__\s*\(\s*"(D_\w+)"\s*\)')
ATTRIBUTE = re.compile(r"\s*\b(MACRO_ADDR|NOT_SDA|SDATA\s*\(\s*\w+\s*\))")
STATEMENT = re.compile(r"^[ \t]*(extern\b[^;{}#]*;)", re.M)


class View:
    """One declaration of a datum: its name, type (element type and dimensions) and attribute."""

    def __init__(self, path, start, end, name, statement):
        self.path, self.start, self.end, self.name = path, start, end, name
        self.attributes = " ".join(" ".join(m.group(1).split()) for m in ATTRIBUTE.finditer(LABEL.sub("", statement)))
        plain = " ".join(ATTRIBUTE.sub("", LABEL.sub("", statement)).split())
        m = re.fullmatch(rf"extern (.*?)\b{re.escape(name)}\s*((?:\[[^\]]*\]\s*)*);", plain)
        self.valid = bool(m) and "(" not in plain
        if self.valid:
            self.base, self.dims = m.group(1).strip(), m.group(2).strip()
            self.plain = plain
            self.element = mp.canonical("NAME", f"extern {re.sub(r'struct +', '', self.base)} NAME;")

    @property
    def array(self):
        return bool(self.dims)

    @property
    def key(self):
        return self.element, re.sub(r"\s", "", self.dims), self.attributes

    @property
    def is_struct(self):
        return "*" not in self.base and not set(re.findall(r"\w+", me.scalar(self.base))) & mp.TYPE_WORDS

    def declaration(self, name):
        text = self.plain[:-1].replace(self.name, name, 1) if self.name != name else self.plain[:-1]
        return text + (f" {self.attributes}" if self.attributes else "") + ";"


def views_in(path, text, names, labels):
    """The file-scope declarations of a symbol: by its names, or with one of its LABELS."""
    found = []
    masked = pe.DIRECTIVE.sub(pe.blank, rn.blank_all(text))
    for start, end, statement in pe.find_externs(text):
        names_here = pe.declared_names(statement) or []
        label = LABEL.search(statement)
        if len(names_here) != 1 or masked[start:end].count("extern") != 1:
            continue
        if label and label.group(1) in labels or not label and names_here[0] in names:
            found.append(View(path, start, end, names_here[0], statement))
    return found


def same_type(a, b):
    return a.element == b.element


def pointer(view, chosen, name, soft):
    """(the address of CHOSEN as a pointer to VIEW's element, casts)"""
    address = name if chosen.array else f"&{name}"
    if soft or same_type(view, chosen) and view.dims.count("[") <= 1 and chosen.dims.count("[") <= 1:
        return address, 0
    return f"({view.base}{'' if view.base.endswith('*') else ' '}*){address}", 1


def rewrite(text, view, chosen, name):
    """(TEXT with each use of VIEW's name as a use of CHOSEN, casts added). None where no simple form exists."""
    casts = 0
    pattern = re.compile(rf"(?<![.\w])(?<!->)\b{re.escape(view.name)}\b")
    at = 0
    out = []
    masked = rn.blank_all(text)
    same = same_type(view, chosen) and re.sub(r"\s|\d", "", view.dims) == re.sub(r"\s|\d", "", chosen.dims)
    while True:
        m = pattern.search(masked, at)
        if not m:
            out.append(text[at:])
            return "".join(out), casts
        start, end = m.span()
        if same:
            out += [text[at:start], name]
            at = end
            continue
        before, after = masked[:start], masked[end:]
        taken = re.search(r"(?<![&\w)\]])\s*&\s*$", before) if not view.array else None
        follows = re.match(r"\s*(\[|\.|->|\+\+|--|[-+*/%&|^]?=(?!=)|[-+])", after)
        sign = follows.group(1) if follows else ""
        if view.array:
            leading = re.search(r"([-+*])\s*$", before)
            soft = sign not in ("[", "-", "+") and not leading and not re.search(r"\bsizeof\b[\s(]*$", before)
            if sign == "[" and same_type(view, chosen) and not chosen.array and re.match(r"\s*\[\s*0\s*\]", after):
                stop = end + re.match(r"\s*\[\s*0\s*\]", after).end()
                out += [text[at:start], name]
                at = stop
                continue
            value, cost = pointer(view, chosen, name, soft)
            if cost and sign in ("[", "-", "+") or value.startswith("&") and sign == "[":
                value = f"({value})"
        elif taken and sign not in (".", "[", "->"):
            start = taken.start() + len(taken.group(0)) - len(taken.group(0).lstrip())
            soft = not sign and not re.search(r"[-+*]\s*$", masked[:start])
            value, cost = pointer(view, chosen, name, soft)
        elif chosen.array and same_type(view, chosen):
            value, cost = f"{name}[0]", 0
        elif view.is_struct and sign == ".":
            address, cost = pointer(view, chosen, name, False)
            stop = end + re.match(r"\s*\.\s*", after).end()
            out += [text[at:start], f"({address})->"]
            at = stop
            casts += cost
            # `&x.f` binds as before: -> and . have the same rank.
            continue
        elif not chosen.array and not view.is_struct and not chosen.is_struct and "=" not in sign.strip("=!<>") \
                and sign not in ("++", "--", "=") and not sign.endswith("=") and not taken:
            value, cost = f"({view.base}){name}", 1
            if sign in ("->", "["):
                value = f"({value})"
        else:
            address, cost = pointer(view, chosen, name, False)
            value, cost = f"*{address}" if sign not in ("[", "->") else f"(*{address})", cost + 1
        out += [text[at:start], value]
        casts += cost
        at = end


def simplify(text, chosen, name):
    """TEXT without the casts of NAME that say again what its declaration says now."""
    base = re.escape(re.sub(r"^struct\s+", "", chosen.base))
    same = rf"(?:struct\s+)?{base}"
    word = rf"{re.escape(name)}\b"
    if chosen.array:
        rules = [(rf"\(\({same}\s*\*\)\s*{word}\)", name), (rf"\(({same})\s*\*\)\s*{word}(?!\s*\[)", name)]
    else:
        rules = [(rf"\(\({same}\s*\*\)\s*&\s*{word}\)\s*->\s*", f"{name}."), (rf"\({same}\s*\*\)\s*&\s*{word}", f"&{name}"),
                 (rf"(?<![\w)])\(\({same}\)\s*{word}\)", name), (rf"(?<![\w)])\({same}\)\s*{word}", name)]
    rules.append((rf"(\([\w ]+\*+\))\s*&\s*\*\s*\([\w ]+\*\)\s*(&?\s*{word})", r"\1\2"))
    rules.append((rf"(\([\w ]+\*+\))\s*\([\w ]+\*+\)\s*(&?\s*{word})", r"\1\2"))
    out, last = [], 0
    for m in [*pe.COMMENT_OR_STRING.finditer(text), None]:
        part = text[last:m.start() if m else len(text)]
        for pattern, new in rules:
            part = re.sub(pattern, new, part)
        out += [part, m.group(0) if m else ""]
        last = m.end() if m else last
    return "".join(out)


def cast_count(texts, names):
    """How many casts stand before these names, one more for each value read through another type."""
    word = rf"&?\s*\b(?:{'|'.join(map(re.escape, sorted(names)))})\b"
    code = "\n".join(rn.blank_all(t) for t in texts.values())
    return len(re.findall(rf"\([\w ]+\**\)\s*{word}", code)) + len(re.findall(rf"\*\s*\([\w ]+\*+\)\s*{word}", code))


class DataTidy(rn.Tidy):
    def symbols_of(self, rel):
        """{symbol label: [views]} of the data this file reaches by a second name."""
        found = {}
        for path in self.paths(rel):
            for m in LABEL.finditer(pe.without_comments(self.texts[path])):
                label = m.group(1)
                readable = [n for n in self.sources.aliases.get(label, ()) if not n.startswith("D_")]
                if len(readable) == 1:
                    found[label] = readable[0]
        out = {}
        for label, name in found.items():
            views = [v for path in self.paths(rel) for v in views_in(path, self.texts[path], {label, name}, {label})]
            if views and all(v.valid for v in views) and any(v.name not in (label, name) for v in views):
                out[label] = name, views
        return out

    def edited(self, rel, label, name, views, chosen, gone, at_own):
        """{path: text}, casts: CHOSEN declared once, and the views in GONE written as uses of it."""
        texts, casts = {p: self.texts[p] for p in self.paths(rel)}, 0
        home = [v for v in views if v.path == rel and v in gone]
        if not home:
            return None
        for path in texts:
            text = texts[path]
            spans = sorted(((v.start, v.end) for v in gone if v.path == path), reverse=True)
            anchor = min(v.start for v in home) if path == rel else None
            if at_own and chosen.path == rel:
                anchor = min(v.start for v in home if v.key == chosen.key) if path == rel else None
            if anchor is not None:
                own = next(v for v in views if v.path == rel and v.start == chosen.start) if chosen.path == rel else chosen
                note = text[own.end:pe.trailing_comment_end(text, own.end)].strip() if own.path == rel else ""
                if "KEPT" in note:
                    note = ""
            for start, end in spans:
                if start == anchor:
                    line = text.rfind("\n", 0, start) + 1
                    text = text[:line] + "\1" + rn.remove_span(text, start, end)[line:]
                else:
                    text = rn.remove_span(text, start, end)
            done = {}
            for v in sorted(gone, key=lambda v: v.name != name):         # the plain name first: the others become it
                if v.name in done or v.name == name and v.key[:2] == chosen.key[:2]:
                    continue
                if v.name in (name, label) and any(o.name in (name, label) and o.key[:2] != v.key[:2] for o in gone):
                    return None
                hidden = v.name == name
                if hidden:                      # its uses change, but the name stays
                    text = re.sub(rf"(?<![.\w])(?<!->)\b{name}\b", name + "\2", text)
                    v2 = View(v.path, v.start, v.end, v.name, "extern int x;")
                    v2.__dict__.update(v.__dict__)
                    v2.name = name + "\2"
                    text, cost = rewrite_marked(text, v2, chosen, name)
                else:
                    text, cost = rewrite(text, v, chosen, name)
                casts += cost
                done[v.name] = True
            if anchor is not None:
                text = text.replace("\1", chosen.declaration(name) + (f" {note}" if note else "") + "\n", 1)
            texts[path] = text
        return texts, casts

    def choices(self, views):
        seen, out = set(), []
        for v in views:
            if v.key not in seen:
                seen.add(v.key)
                out.append(v)
        return out

    def solve_symbol(self, rel, label, name, views, limit):
        """The best (casts, texts, names gone) for one symbol of one file, or None and why not."""
        extra = {v.name for v in views} - {label, name}
        if any(re.search(rf"\b{re.escape(n)}\b", t) for n in extra for t in self.shared.values()):
            return None, "shared code uses the alias"
        def attempt(gone):
            options, why = [], ""
            names = {v.name for v in gone} | {label, name}
            before, most = cast_count({p: self.texts[p] for p in self.paths(rel)}, names), limit + len(names - {label, name}) - 1
            for chosen in self.choices(gone):
                for at_own in (False, True):
                    got = self.edited(rel, label, name, views, chosen, gone, at_own)
                    if not got:
                        continue
                    clean = {path: simplify(text, chosen, name) for path, text in got[0].items()}
                    for texts in (clean, got[0]) if clean != got[0] else (clean,):
                        cost = cast_count(texts, names) - before
                        if cost <= most:
                            options.append((cost, not chosen.is_struct, at_own, len(options), texts))
            for cost, *_, texts in sorted(options, key=lambda o: o[:4]):
                bad = "a file that has to stay uses the alias" if self.touches_left(texts) else self.cc.different(rel, self.texts, texts)
                if not bad:
                    return (cost, texts), ""
                why = why or (bad if isinstance(bad, str) else " ".join(sorted(bad)))
            return None, why or "needs too many casts"
        got, why = attempt(views)
        if got:
            return (*got, extra), ""
        if len(extra) > 1 or any(v.name in (label, name) for v in views) is False:
            # One alias at a time next to the plain name, or into another alias.
            for alias in sorted(extra):
                group = [v for v in views if v.name in (alias, label, name)]
                if len(group) < len(views) and len({v.name for v in group}) > 1:
                    got, _ = attempt(group)
                    if got:
                        return (*got, {alias}), why
        return None, why

    def land(self, rel, limit, write):
        gone, notes, skip = 0, [], set()
        while True:
            todo = [(label, *row) for label, row in sorted(self.symbols_of(rel).items()) if label not in skip]
            if not todo:
                return gone, notes
            label, name, views = todo[0]
            got, why = self.solve_symbol(rel, label, name, views, limit)
            if got:
                cost, texts, names = got
                for path, text in texts.items():
                    if text != self.texts[path]:
                        self.texts[path] = text
                        if write:
                            (rn.ROOT / path).write_text(text, errors="surrogateescape")
                gone += len(names)
                if cost:
                    notes.append(f"{name}: {cost} casts for {' '.join(sorted(names))}")
            if not got or not why:
                skip.add(label)
            if not got:
                notes.append(f"{name}: kept {' '.join(sorted({v.name for v in views} - {label, name}))}: {why}")


def rewrite_marked(text, view, chosen, name):
    """rewrite() for a name that stays the same: the uses to change carry a mark."""
    marked = "MARKED_" + name
    text = text.replace(name + "\2", marked)
    view.name = marked
    text, casts = rewrite(text, view, chosen, name)
    return text and text.replace(marked, name), casts


def main():
    args = sys.argv[1:]
    limit = int(args[args.index("--casts") + 1]) if "--casts" in args else 2
    files = [a for a in args if a.endswith(".c")]
    tidy = DataTidy(rn.Compiler())
    files = files or [rel for rel in tidy.sources.files if tidy.symbols_of(rel)]
    before = sum(len({v.name for v in views} - {label, name}) for rel in files
                 for label, (name, views) in tidy.symbols_of(rel).items())
    total = 0
    for rel, (gone, notes) in zip(files, tidy.pool.map(lambda rel: tidy.land(rel, limit, "--write" in args), files)):
        total += gone
        print(f"{rel}: {gone} gone", flush=True)
        for note in notes:
            print(f"    {note}"[:240])
    print(f"{total} of {before} aliases {'gone' if '--write' in args else 'could go'}")


if __name__ == "__main__":
    main()
