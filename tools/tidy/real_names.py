#!/usr/bin/env python3
"""
Call a function by its real name where a file has a second name with other types for it.

  bash tools/docker/run.sh python tools/tidy/real_names.py                      # dry run: what would go
  bash tools/docker/run.sh python tools/tidy/real_names.py --write [NAME...]    # only these functions
  bash tools/docker/run.sh python tools/tidy/real_names.py --write --headers    # may also correct a header's prototype
  bash tools/docker/run.sh python tools/tidy/real_names.py --not NAME,NAME      # all but these
  bash tools/docker/run.sh python tools/tidy/real_names.py --leave LIST          # do not touch the files that LIST names
  bash tools/docker/run.sh python tools/tidy/real_names.py --definitions --write    # definitions named func_X_r
  bash tools/docker/run.sh python tools/tidy/real_names.py --since HEAD         # is all code still the same, in all versions?

`extern void stick_target_v(int, float) __asm__("func_L00_00211F80");` is stick_target, whose header says
`(float, int)`. Whole numbers and floats travel in registers of their own, so the order between the two kinds is free:
the call becomes `stick_target(f, i)`. A value cast is added where the types differ. tools/tidy/func_aliases.py takes
the aliases whose types are the header's; this takes the rest.

The proof is the compiler's own output: each version of the game compiles the file before and after, and the assembly
of every function must be the same text. An alias goes only if all its calls pass. --headers also tries the types of
the aliases as the header's prototype, with every user of the function rewritten, and keeps the one that needs the
fewest aliases. Run it in the container; then tools/format.py, tools/tidy/prune_externs.py and tools/gate_loop.py.
"""
import atexit
import collections
import concurrent.futures
import hashlib
import itertools
import re
import shutil
import subprocess
import sys
import tempfile
import threading
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import merge_types as mt  # noqa: E402
import move_externs as me  # noqa: E402
import move_protos as mp  # noqa: E402
import prune_externs as pe  # noqa: E402

ROOT = pe.ROOT
WORKERS = 6
LABEL = re.compile(r'\s*__asm__\s*\(\s*"(func_(?:[A-Z]\w*?_)?[0-9A-Fa-f]{8})"\s*\)')
DECLARATION = re.compile(r"^[ \t]*((?:extern\b|(?!return\b|typedef\b|static\b|else\b|goto\b)[A-Za-z_])[^;{}=#]*?__asm__\s*\([^)]*\)[^;{}]*;)", re.M)
RANK = {"char": 1, "short": 2, "int": 4, "long": 8}


# ---- types ----

def kind(typ):
    """'float' for a float register, else 'int'. A struct by value has a class of its own."""
    scalar = me.scalar(typ)
    if scalar == "float":
        return "float"
    return "int" if scalar in ("void *", "double") or set(scalar.split()) & set(RANK) else scalar


def width(typ):
    scalar = me.scalar(typ)
    return next((RANK[w] for w in ("char", "short", "long", "int") if w in scalar.split()), 0)


def params_of(prototype):
    """Parameter types; [] for `(void)`, None for `()`."""
    params = prototype[1]
    if not params:
        return None
    return [] if [p.strip() for p in params] == ["void"] else params


def order_map(source, target):
    """For each place in target, the place in source its value comes from. None if the two do not fit."""
    if len(source) != len(target):
        return None
    waiting = collections.defaultdict(list)
    for at, typ in enumerate(source):
        waiting[kind(typ)].append(at)
    try:
        return [waiting[kind(typ)].pop(0) for typ in target]
    except IndexError:
        return None


def is_literal(argument):
    return bool(re.fullmatch(r"\(?\s*-?\s*(?:0[xX][0-9A-Fa-f]+|\d+)[uUlL]*\s*\)?|[A-Z][A-Z0-9_]*", argument.strip()))


def cast(typ, argument):
    argument = argument.strip()
    simple = re.fullmatch(r"[&*]?\s*[\w.]+(?:->[\w.]+|\[[^\[\]]*\]|\([^()]*\))*", argument)
    return f"({typ}){argument}" if simple else f"({typ})({argument})"


def convert(argument, source, target):
    """The argument of a source parameter, as a target parameter takes it."""
    argument = argument.strip()
    a, b = me.scalar(source), me.scalar(target)
    if a == b or is_literal(argument) and b != "void *" or argument == "0":
        return argument
    # A pointer that was a number for the first type only: (int)moby is moby again.
    back = re.fullmatch(r"\((?:int|s32|void \*)\)([\w.>\[\]-]+)", argument)
    if b == "void *" and back:
        return back.group(1)
    if a == "void *" and back and argument.startswith("(void *)"):
        argument = back.group(1)
    if b == "void *":
        return cast("void *", argument)
    if a == "void *":
        return cast("int" if width(target) <= 4 else "long", argument)
    if width(source) < width(target) or width(source) == width(target) != 4:
        return cast(plain_type(source), argument)
    return argument


def plain_type(typ):
    """A type without its parameter name."""
    typ = " ".join(typ.split())
    words = re.findall(r"\w+|\*", typ)
    if len(words) > 1 and re.fullmatch(r"\w+", words[-1]) and words[-1] not in mp.TYPE_WORDS \
            and words[-2] not in ("struct", "union", "enum", "const", "volatile"):
        typ = re.sub(r"\s*\b\w+$", "", typ)
    return typ


# ---- calls ----

def close_of(masked, at):
    """Offset after the bracket that closes the one at AT."""
    depth = 0
    for i in range(at, len(masked)):
        if masked[i] in "([{":
            depth += 1
        elif masked[i] in ")]}":
            depth -= 1
            if not depth:
                return i + 1
    return len(masked)


def blank_all(text):
    """Comments and strings blanked, all else kept: a call in a macro counts too."""
    return pe.COMMENT_OR_STRING.sub(pe.blank, text)


def split_arguments(text):
    masked = blank_all(text)
    parts, depth, last = [], 0, 0
    for i, ch in enumerate(masked):
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
        elif ch == "," and not depth:
            parts.append(text[last:i])
            last = i + 1
    parts.append(text[last:])
    return [] if len(parts) == 1 and not parts[0].strip() else [p.strip() for p in parts]


def result_cast(before, after, source, target):
    """The cast that gives the target's result the source's type, or None if the place does not need one."""
    a, b = me.scalar(source), me.scalar(target)
    statement = re.search(r"[;{})]\s*$|\belse\s*$|\bdo\s*$|:\s*$", before) and re.match(r"\s*;", after)
    if statement and not re.search(r"\(\s*[\w ]+\**\s*\)\s*$", before) or a == "void":
        return None
    if a == "void *":
        used = re.match(r"\s*\)*\s*(?:->|\[)", after) or re.search(r"\*\s*$|[+\-]\s*$", before) or re.match(r"\s*[+\-]", after)
        same = re.sub(r"\bstruct\s+|\s", "", source) == re.sub(r"\bstruct\s+|\s", "", target)
        return plain_type(source) if b != "void *" or used and not same else None
    return plain_type(source) if a != b else None


# The start of a line that puts an assembly file here; its argument is the symbol, not the readable name.
ASSEMBLY = re.compile(r"\b(?:ASM_FUNC|LINKER_REMNANT|PREBUILT_ASM|INCLUDE_ASM)\([^;\n]*\Z")


def rewrite_calls(text, name, new, source, target, casts=True):
    """Every use of NAME, whose prototype is SOURCE, as a use of NEW with prototype TARGET. None if a call does not fit.

    CASTS=False leaves out the casts of values: C converts them itself, and sometimes only that gives the same code.
    """
    while True:
        masked = blank_all(text)
        m = re.search(rf"(?<![.\w])(?<!->)\b{re.escape(name)}\b", masked)
        if not m:
            return text.replace("\0", "")
        after = re.compile(r"\s*\(").match(masked, m.end())
        if ASSEMBLY.search(masked, 0, m.start()):
            text = text[:m.start()] + mark(name) + text[m.end():]  # it names a file there
            continue
        if not after:
            text = text[:m.start()] + mark(new) + text[m.end():]
            continue
        stop = close_of(masked, after.end() - 1)
        arguments = split_arguments(text[after.end():stop - 1])
        mine, theirs = params_of(source), params_of(target)
        if theirs is None:
            values = arguments
        elif mine is None:
            values = arguments
        elif theirs[-1:] == ["..."]:
            fixed = len(theirs) - 1
            if any(kind(p) != "int" for p in mine[:fixed]) or len(arguments) < fixed:
                return None
            values = [convert(a, p, q) for a, p, q in zip(arguments, mine, theirs[:fixed])] + arguments[fixed:]
        else:
            places = order_map(mine, theirs)
            if places is None or len(arguments) != len(mine):
                return None
            values = [convert(arguments[at], mine[at], theirs[i]) if casts else arguments[at] for i, at in enumerate(places)]
        call = f"{mark(new)}({', '.join(values)})"
        typ = result_cast(masked[:m.start()], masked[stop:], source[0], target[0])
        if typ and (casts or "*" in typ):
            call = f"({typ}){call}"
            if re.match(r"\s*(?:->|\[|\.)", masked[stop:]):
                call = f"({call})"
        text = text[:m.start()] + call + text[stop:]


def mark(name):
    """A spelling the search does not find again, for a new name equal to the old one."""
    return name[0] + "\0" + name[1:]


# ---- declarations ----

def aliases_in(text, label=None):
    """[(start, end, alias, label, prototype)] of the function aliases in TEXT, inside functions too."""
    found = []
    masked = pe.DIRECTIVE.sub(pe.blank, blank_all(text))
    for m in DECLARATION.finditer(masked):
        statement = text[m.start(1):m.end(1)]
        got = LABEL.search(statement)
        if not got or label and got.group(1) != label:
            continue
        plain = LABEL.sub("", statement)
        names = pe.declared_names(plain) or []
        if me.QUALIFIED.search(plain) or len(names) != 1 or re.search(rf"\(\s*\*\s*{re.escape(names[0])}\b", plain):
            continue
        prototype = me.split_prototype(names[0], plain)
        if prototype:
            found.append((m.start(1), m.end(1), names[0], got.group(1), prototype))
    return found


def remove_span(text, start, end):
    """TEXT without the declaration, its own comment and, if nothing else is on it, its line."""
    stop = pe.trailing_comment_end(text, end)
    line = text.rfind("\n", 0, start) + 1
    if not text[line:start].strip() and text[stop:stop + 1] == "\n":
        return text[:line] + text[stop + 1:]
    return text[:start] + text[stop:]


def is_definition(masked, name):
    return re.search(rf"^(?!extern\b)[A-Za-z_][^;{{}}=\n#]*\b{re.escape(name)}\s*\([^;{{}}]*\)\s*\{{", masked, re.M)


# ---- the compiler ----

FUNCTION = re.compile(r"^\t\.ent\t(\S+)\n(.*?)^\t\.end\t\1\n", re.M | re.S)


def parts_of(assembly):
    """{function: its assembly} and, under '', all that is outside functions. Label numbers are counted from 1 in each."""
    def numbered(text):
        seen = {}
        return re.sub(r"\$(L[A-Za-z]*)(\d+)", lambda m: f"${m.group(1)}{seen.setdefault(m.group(0), len(seen))}", text)
    out = {m.group(1): numbered(m.group(2)) for m in FUNCTION.finditer(assembly)}
    rest = FUNCTION.sub("", assembly)
    rest = re.sub(r"^\t\.(?:file|globl)\t.*\n", "", rest, flags=re.M)
    # The size of a symbol matters only where it puts the symbol in small data. The assembler takes the last line of a
    # symbol that has two of them (an int and, by an alias, its first byte).
    sizes = dict(re.findall(r"^\t\.extern\t(\S+), (\d+)$", rest, re.M))
    small = sorted(f"{name} small" for name, size in sizes.items() if 0 < int(size) <= 2)
    rest = re.sub(r"^\t\.extern\t.*\n", "", rest, flags=re.M)
    out[""] = numbered(rest) + "\n".join(small)
    return out


class Compiler:
    """The C compiler as the build runs it, up to the assembly text."""

    def __init__(self):
        sys.path.insert(0, str(ROOT / "tools"))
        import file_cflags, srcnames, try_func, version_src, versions
        from libgcc_units import gcc323_sources
        from toolchain import sn, start_wineserver
        start_wineserver()
        self.sn, self.tf, self.vs, self.versions, self.srcnames = sn, try_func, version_src, versions, srcnames
        self.flags, self.gcc323 = file_cflags.load(), gcc323_sources()
        (ROOT / "build-sn/tidy").mkdir(parents=True, exist_ok=True)
        self.work = Path(tempfile.mkdtemp(prefix="names_", dir=ROOT / "build-sn/tidy"))
        atexit.register(shutil.rmtree, self.work, ignore_errors=True)
        self.counter, self.lock, self.cache = itertools.count(), threading.Lock(), {}
        self.overrides = {v.key: collections.defaultdict(dict) for v in versions.OTHERS}
        for v in versions.OTHERS:
            for name, path in version_src.overrides(v).items():
                self.overrides[v.key][version_src.shared_file(v, path).as_posix()][name] = path.relative_to(ROOT).as_posix()

    def keys(self, rel):
        """The versions with an object of their own for this file, the primary one first."""
        asks = self.vs.asks_version(rel)
        return ["pal"] + [v.key for v in self.versions.OTHERS if asks or self.overrides[v.key].get(rel)]

    def command(self, rel, out, source, include):
        flags = ["-O2", "-G2", "-Wimplicit", *([f"-I{include}"] if include else []), "-Iinclude", *self.flags.get(rel, []), "-S", "-o", out, source]
        if rel in self.tf.EE29_01_SOURCES:
            return [str(self.tf.CC29_01.resolve()), *flags]
        if rel in self.tf.EE29_SOURCES:
            return self.sn(self.tf.CC29, *flags[:-4], self.tf.EE29_INC, *flags[-4:])
        if rel in self.gcc323:
            return [sys.executable, "tools/gcc323.py", *flags]
        return self.sn(self.tf.CC, *flags)

    def splice(self, rel, key, texts):
        text = texts[rel]
        if key == "pal":
            return text
        lines, plain = text.splitlines(), self.srcnames.canon(text).splitlines()
        spans, extra = [], []
        tag = self.versions.get(key).tag
        for name, path in self.overrides[key].get(rel, {}).items():
            body = texts[path].rstrip("\n").splitlines()
            if name.startswith(f"func_{tag}_"):
                extra += body
                continue
            spans.append((*definition_lines(plain, name), body))
        for first, last, body in sorted(spans, reverse=True):
            lines[first:last + 1] = body
        return "\n".join([f"#define VERSION_{key.upper()} 1"] + lines + extra) + "\n"

    def assembly(self, rel, key, texts, include=None):
        """{function: assembly}, or the compiler's words if it fails."""
        source = self.splice(rel, key, texts)
        stamp = hashlib.sha1(f"{rel}\0{key}\0{include and include.stamp}\0{source}".encode(errors="surrogateescape")).hexdigest()
        if stamp in self.cache:
            return self.cache[stamp]
        base = self.work / f"t{next(self.counter)}"
        c, s = base.with_suffix(".c"), base.with_suffix(".s")
        c.write_text(source, errors="surrogateescape")
        folder = include.path.relative_to(ROOT).as_posix() if include else None
        run = subprocess.run(self.command(rel, s.relative_to(ROOT).as_posix(), c.relative_to(ROOT).as_posix(), folder), cwd=ROOT,
                             capture_output=True, text=True, errors="replace")
        ok = run.returncode == 0 and s.exists()
        result = parts_of(s.read_text(errors="surrogateescape")) if ok else run.stdout + run.stderr
        implicit = re.findall(r"implicit declaration of function `(\w+)'", run.stdout + run.stderr)
        if ok and implicit:
            result["implicit"] = " ".join(sorted(implicit))
        c.unlink()
        s.unlink(missing_ok=True)
        self.cache[stamp] = result
        return result

    def headers_changed(self):
        """Good answers stay good: each user was just compiled with the new header. A failure may be out of date."""
        self.cache = {stamp: result for stamp, result in self.cache.items() if not isinstance(result, str)}

    def different(self, rel, before, after, include=None, old_include=None):
        """Names of the functions that change in any version; a string if it does not compile."""
        found = set()
        for key in self.keys(rel):
            old = self.assembly(rel, key, before, old_include)
            new = self.assembly(rel, key, after, include)
            for about, words in ("does not compile before the change: ", old), ("", new):
                if isinstance(words, str):
                    lines = [l for l in words.splitlines() if not re.search("warning|In function|At top level|In file incl|^  +from", l)]
                    return f"{about}{key}: " + " | ".join(l.split("/")[-1] for l in lines[:3])
            found |= {n or "data" for n in set(old) | set(new) if n != "implicit" and old.get(n) != new.get(n)}
            if set(new.get("implicit", "").split()) - set(old.get("implicit", "").split()):
                return "a function is used before its declaration"
        return found


def definition_lines(lines, name):
    """(first, last) line of the assembly stub or C definition of NAME, as tools/try_func.py finds it."""
    stub = re.compile(rf"^\s*(?:INCLUDE_ASM|ASM_FUNC|PREBUILT_ASM)\([^)]*\b{name}\)")
    head = re.compile(rf"^(?!extern\b)[A-Za-z_].*?\b{name}(?:_r)?\s*\(")
    for i, line in enumerate(lines):
        if stub.match(line):
            return i, i
    for i, line in enumerate(lines):
        if head.match(line) and not line.rstrip().endswith(";"):
            depth, seen = 0, False
            for j in range(i, len(lines)):
                depth += lines[j].count("{") - lines[j].count("}")
                seen = seen or "{" in lines[j]
                if seen and not depth:
                    return i, j
    raise SystemExit(f"{name}: no definition to replace")


class Include:
    """A copy of include/ made of links, with some files changed: {path in include/: text}."""

    def __init__(self, compiler, files):
        self.files = files
        self.stamp = hashlib.sha1(repr(sorted(files.items())).encode()).hexdigest()
        self.path = compiler.work / f"inc{next(compiler.counter)}"
        # A header finds its neighbours in its own folder first, so the whole tree is there.
        subprocess.run(["cp", "-rl", str(ROOT / "include"), str(self.path)], check=True)
        for name, text in files.items():
            (self.path / name).unlink()
            (self.path / name).write_text(text)

    def drop(self):
        shutil.rmtree(self.path, ignore_errors=True)


# ---- the work on one function ----

def shape(prototype):
    params = params_of(prototype)
    return me.scalar(prototype[0]), None if params is None else tuple(me.scalar(p) for p in params)


def declaration(name, prototype):
    result, params = prototype
    space = "" if result.endswith("*") else " "
    return f"extern {result}{space}{name}({', '.join(params)});"


def neutral(prototype):
    """A prototype for a header: only built-in types. None if it needs a type of its own."""
    params = params_of(prototype)
    if params is None:
        return None
    result, kinds = me.scalar(prototype[0]), [me.scalar(p) for p in params]
    if any(mp.NEEDS_TYPES.search(k) for k in [result, *kinds]):
        return None
    return result, kinds or ["void"]


class Tidy:
    def __init__(self, compiler):
        self.cc = compiler
        self.sources = me.Sources()
        self.texts = dict(self.sources.text)
        self.fragments, self.dirty = {}, set()
        for rel in self.sources.files:
            stem = rel[len("src/"):-len(".c")]
            paths = sorted(p.relative_to(ROOT).as_posix() for p in ROOT.glob(f"src/versions/*/{stem}/*.c"))
            self.fragments[rel] = paths
            for path in paths:
                self.texts[path] = (ROOT / path).read_text(errors="surrogateescape")
        self.shared = {p.relative_to(ROOT).as_posix(): p.read_text(errors="replace") for p in (ROOT / "include").rglob("*.inc")
                       if "data_inc" not in p.parts}
        self.pool = concurrent.futures.ThreadPoolExecutor(WORKERS)
        # Files that someone else works on: `--leave LIST`, a file with one path on each line.
        self.leave = set(Path(sys.argv[sys.argv.index("--leave") + 1]).read_text().split()) if "--leave" in sys.argv else set()

    def touches_left(self, texts):
        """Whether these new texts change a file that has to stay as it is."""
        return any(path in self.leave and text != self.texts[path] for path, text in texts.items())

    def paths(self, rel):
        return [rel, *self.fragments[rel]]

    def labels(self):
        found = collections.Counter()
        for rel in self.sources.files:
            for path in self.paths(rel):
                found.update(row[3] for row in aliases_in(self.texts[path]))
        return found

    def name_of(self, label):
        readable = [n for n in self.sources.aliases.get(label, ()) if not re.match(r"(?:func|D)_", n)]
        return readable[0] if len(readable) == 1 else label

    def header_of(self, label):
        """(header, prototype) that include/ has for this function, or None."""
        row = self.sources.existing.get(self.sources.symbol(label))
        if not row:
            return None
        found = me.split_prototype(pe.declared_names(row[1])[0], row[1])
        return (row[0], found) if found else None

    def own_views(self, text, names):
        """[(start, end, prototype)] of the file's own plain declarations of the function."""
        rows = []
        for start, end, statement in me.declarations(text):
            found = pe.declared_names(statement) or []
            if len(found) == 1 and found[0] in names and not me.QUALIFIED.search(statement):
                prototype = me.split_prototype(found[0], statement)
                if prototype:
                    rows.append((start, end, prototype))
        return rows

    def edited(self, rel, label, target, old, header, keep_own, casts=True, local=False):
        """{path: new text} with the aliases of LABEL gone and all calls as TARGET wants them. None if a call does not fit.

        KEEP_OWN: the file's own plain declaration stays the one its calls use, instead of TARGET.
        LOCAL: the file declares TARGET itself, because it defines the function.
        """
        name = self.name_of(label)
        names = {label, name}
        texts = {path: self.texts[path] for path in self.paths(rel)}
        owns = self.own_views(texts[rel], names)
        starts = [m.start() for m in (is_definition(blank_all(texts[rel]), n) for n in names) if m]
        defined = bool(starts)
        if keep_own and not owns or defined and owns and not keep_own and not local:
            return None
        plain = owns[0][2] if owns else old             # what the calls by the real name use today
        view = plain if keep_own else target
        rows = {}
        for path in texts:
            for _, _, alias, _, prototype in aliases_in(texts[path], label):
                rows[alias] = prototype
        if any(is_definition(blank_all(t), alias) for t in texts.values() for alias in rows):
            return None
        first = None
        for path in texts:
            text = texts[path]
            spans = [row[:2] for row in aliases_in(text, label)]
            if path == rel and (not defined or local):
                spans += [row[:2] for row in owns]
            for start, end in sorted(set(spans), reverse=True):
                if path == rel:
                    first = start
                text = remove_span(text, start, end)
            if plain and shape(plain) != shape(view):
                for spelling in names:
                    text = rewrite_calls(text, spelling, name, plain, view, casts)
                    if text is None:
                        return None
            for alias, prototype in rows.items():
                text = rewrite_calls(text, alias, name, prototype, view, casts)
                if text is None:
                    return None
            texts[path] = text
        if header and not keep_own and not local:
            if rows and f'"{header}"' not in texts[rel]:
                texts[rel] = add_include(texts[rel], header)
        elif first is not None and not (defined and (starts[0] < first or owns and owns[0][0] < first and not local)):
            at = texts[rel].rfind("\n", 0, first) + 1
            texts[rel] = texts[rel][:at] + declaration(name, view) + "\n" + texts[rel][at:]
        return texts

    def users(self, label, aliases):
        """(files that name the function, shared code that names it, {shared code: files that include it})"""
        pattern = re.compile(rf"\b(?:{'|'.join(map(re.escape, sorted({label, self.name_of(label), *aliases})))})\b")
        found = [rel for rel in self.sources.files if any(pattern.search(self.texts[p]) for p in self.paths(rel))]
        inc = [p for p, t in self.shared.items() if pattern.search(t)]
        takers = {path: self.takers(path) for path in inc}
        return found + sorted({rel for rels in takers.values() for rel in rels} - set(found)), inc, takers

    def takers(self, path):
        """The files that include this shared code, also by way of other shared code."""
        waiting, wanted = [path], set()
        while waiting:
            name = waiting.pop()[len("include/"):]
            wanted.add(name)
            waiting += [p for p, t in self.shared.items() if f'"{name}"' in t and p[len("include/"):] not in wanted]
        return {rel for rel in self.sources.files if any(f'"{w}"' in self.texts[p] for w in wanted for p in self.paths(rel))}

    def alias_users(self, label, users):
        return [rel for rel in users if any(aliases_in(self.texts[p], label) for p in self.paths(rel))]

    def trial(self, rels, label, target, old, header, include, most=None):
        """{rel: (new texts or None, reason)}. Stops when more than MOST files have failed."""
        def one(rel):
            why = "a call does not fit"
            tried = []
            here = next(filter(None, (me.definition_prototype(n, self.texts[rel]) for n in (self.name_of(label), label))), None)
            here = here and (here[0], here[1] or ["void"])
            for keep_own, casts, local in ((False, True, True), (False, True, False), (True, True, False), (False, False, True),
                                           (False, False, False), (True, False, False)):
                if local and not here:
                    continue
                new = self.edited(rel, label, here if local else target, old, header, keep_own, casts, local)
                if new is not None and self.touches_left(new):
                    why = "a file that has to stay uses the alias"
                    continue
                if new is not None and new not in tried:
                    tried.append(new)
                    bad = self.cc.different(rel, self.texts, new, include)
                    if not bad:
                        return new, ""
                    if isinstance(why, str):
                        why = bad
            return None, why
        results, step = {}, len(rels) if most is None else 2 * WORKERS
        for at in range(0, len(rels), step or 1):
            results.update(zip(rels[at:at + step], self.pool.map(one, rels[at:at + step])))
            if most is not None and sum(new is None for new, _ in results.values()) > most:
                break
        return results

    def solve(self, label, headers, write):
        """Take what can go for one function. (aliases gone, aliases left, notes)"""
        counts, views, spelled = collections.Counter(), {}, collections.defaultdict(dict)
        mine = self.alias_users(label, self.sources.files)
        for rel in mine:
            for path in self.paths(rel):
                for _, _, alias, _, prototype in aliases_in(self.texts[path], label):
                    counts[shape(prototype)] += 1
                    views.setdefault(shape(prototype), prototype)
                    spelled[alias][shape(prototype)] = prototype
        users, in_shared, takers = self.users(label, spelled)
        name, row = self.name_of(label), self.header_of(label)
        header, old = row if row else (None, None)
        total = {rel: sum(len(aliases_in(self.texts[p], label)) for p in self.paths(rel)) for rel in mine}
        order = [views[s] for s, _ in counts.most_common()]
        best, seen = None, set()
        for target in ([old] if old else []) + [p for p in order if not old or shape(p) != shape(old)]:
            changed = bool(old) and shape(target) != shape(old)
            files = {}
            if changed:
                target = neutral(target)
                if not headers or target is None or shape(target) in seen:
                    continue
                seen.add(shape(target))
                text = (ROOT / "include" / header).read_text()
                line = self.sources.existing[self.sources.symbol(label)][1]
                files[header] = text.replace(line, declaration(pe.declared_names(line)[0], target))
            shared = self.shared_edited(label, target, old, in_shared, spelled)
            if shared is None:
                continue
            files.update(shared)
            include = Include(self.cc, files) if files else None
            # A file whose shared code changed has to pass: that code no longer knows the alias.
            must = {rel for path in shared for rel in takers["include/" + path]}
            results = self.trial(mine, label, target, old, header, include)
            gone = sum(total[rel] for rel, (new, _) in results.items() if new is not None)
            if include and best and gone <= best[0]:
                include.drop()
                continue
            if include:
                # Every file that keeps its alias, or has none, still has to compile as before.
                others = [rel for rel in users if results.get(rel, (None,))[0] is None]
                rest = self.trial([r for r in others if r not in mine], label, target, old, header, include,
                                  gone - (best[0] if best else 0))
                kept = {r: self.keep_alias(r, label, target, old, include) for r in others if r in mine}
                bad = [r for r, (new, _) in rest.items() if new is None]
                # A few files that need the old prototype are better off with an alias than all the others.
                if bad and gone - len(bad) > (best[0] if best else 0) and not must & set(bad):
                    given = {r: self.give_alias(r, label, old, include) for r in bad}
                    if all(given.values()):
                        rest.update({r: (new, "gets an alias with the old prototype") for r, new in given.items()})
                        gone, bad = gone - len(bad), []
                include.drop()
                bad += [r for r, new in kept.items() if new is None or r in must]
                if bad:
                    print(f"  {name} as {declaration(name, target)}: {gone} would go, but {len(bad)} other users change: {bad[:2]}")
                    print(f"      {(rest.get(bad[0]) or results.get(bad[0]))[1]}"[:260])
                    continue
                results = {**results, **rest, **{r: (new, results[r][1]) for r, new in kept.items()}}
            if best is None or gone > best[0]:
                best = (gone, target, results, files)
            if gone == sum(total.values()):
                break
        if not best:
            return 0, sum(total.values()), {}
        gone, target, results, new_header = best
        notes = {rel: why for rel, (_, why) in results.items() if why}
        if header in new_header:
            print(f"  header: {declaration(name, target)}")
        if not write:
            return gone, sum(total.values()) - gone, notes
        for rel, (new, _) in results.items():
            if new is not None:
                for path, text in new.items():
                    if text != self.texts[path]:
                        self.texts[path] = text
                        self.dirty.add(path)
        if new_header:
            for path, text in new_header.items():
                (ROOT / "include" / path).write_text(text)
                if path.endswith(".inc"):
                    self.shared["include/" + path] = text
            if header in new_header:
                symbol = self.sources.symbol(label)
                written = pe.declared_names(self.sources.existing[symbol][1])[0]
                self.cc.headers_changed()
                self.sources.existing[symbol] = (header, declaration(written, target))
        self.save()
        return gone, sum(total.values()) - gone, notes

    def shared_edited(self, label, target, old, paths, aliases):
        """{path in include/: text} of the shared code that changes when its calls are as TARGET wants them, or None if one does not fit."""
        name, files = self.name_of(label), {}
        for path in paths:
            text = self.shared[path]
            views = [(alias, prototype) for alias, shapes in aliases.items() for prototype in shapes.values()]
            if old and shape(old) != shape(target):
                views += [(label, old), (name, old)]
            for spelling, prototype in views:
                if len(aliases.get(spelling, "1")) > 1 and re.search(rf"\b{spelling}\b", text):
                    return None                     # its files give this alias several types
                text = rewrite_calls(text, spelling, name, prototype, target)
                if text is None:
                    return None
            if text != self.shared[path]:
                files[path[len("include/"):]] = text
        return files

    def give_alias(self, rel, label, old, include):
        """The file with a name of its own for the function as the header had it, or None."""
        name, text = self.name_of(label), self.texts[rel]
        if name == label or f"{name}_r" in text or is_definition(blank_all(text), name) or is_definition(blank_all(text), label):
            return None
        if any(re.search(rf"{ASSEMBLY.pattern[:-2]}\b{label}\b", self.texts[path]) for path in self.paths(rel)):
            return None
        texts = {path: mt.rename_code(self.texts[path], {name: f"{name}_r", label: f"{name}_r"}) for path in self.paths(rel)}
        if self.own_views(text, {name, label}):
            return None
        line = declaration(f"{name}_r", old)[:-1] + f' __asm__("{label}");\n'
        first = re.search(r"^#include [^\n]*\n(?:#include [^\n]*\n|\s*\n(?=#include))*", texts[rel], re.M)
        at = first.end() if first else 0
        texts[rel] = texts[rel][:at] + line + texts[rel][at:]
        return None if self.touches_left(texts) or self.cc.different(rel, self.texts, texts, include) else texts

    def keep_alias(self, rel, label, target, old, include):
        """The file with its alias, and its plain calls as the header's new prototype wants them."""
        name, texts = self.name_of(label), {}
        for path in self.paths(rel):
            text = self.texts[path]
            for spelling in {label, name}:
                text = rewrite_calls(text, spelling, name, old, target)
                if text is None:
                    return None
            texts[path] = text
        return None if self.touches_left(texts) or self.cc.different(rel, self.texts, texts, include) else texts

    def save(self):
        for path in self.dirty:
            (ROOT / path).write_text(self.texts[path], errors="surrogateescape")
        self.dirty.clear()


class Definitions(Tidy):
    """`u64 func_001F4868_r(s32 index) {` becomes a definition of GetEffectTex, or at least of GetEffectTex_r."""

    HEAD = re.compile(r"^(?!extern\b)[A-Za-z_][^;{}=\n]*?\b(\w+)_r\s*\([^;{}]*\)\s*\{", re.M)

    def found(self):
        found = []
        for rel in self.sources.files:
            for word in sorted(set(self.HEAD.findall(blank_all(self.texts[rel])))):
                names = {word} | self.sources.aliases.get(word, set())
                label = next((n for n in names if n.startswith("func_")), None)
                if label and self.name_of(label) != label:
                    found.append((rel, label, f"{word}_r"))
        return found

    def type_homes(self, name):
        """[the header that defines this type], if there is one."""
        for path in sorted((ROOT / "include").rglob("*.h")):
            if re.search(rf"^\}}[^;\n]*\b{name}\b[^;\n]*;", path.read_text(errors="replace"), re.M):
                return [path.relative_to(ROOT / "include").as_posix()]
        return []

    def by_name(self, rel, label, name, second, prototype, old, declare):
        """The file with the function defined as NAME, and declared as the definition has it before its first use."""
        texts = {}
        for path in self.paths(rel):
            text = self.texts[path]
            spans = {row[:2] for row in aliases_in(text, label) if row[2] == second}
            spans |= {row[:2] for row in self.own_views(text, {label, name})}
            for start, end in sorted(spans, reverse=True):
                text = remove_span(text, start, end)
            plain = next((row[2] for row in self.own_views(self.texts[path], {label, name})), old)
            for spelling in (label, name) if plain and shape(plain) != shape(prototype) else ():
                text = text and rewrite_calls(text, spelling, name, plain, prototype)
            if text is None:
                return None
            texts[path] = re.sub(rf"\b{second}\b", name, text)
        text = texts[rel]
        used = re.search(rf"\b{name}\s*\(", blank_all(text)).start()
        at = is_definition(blank_all(text), name).start()
        if declare and used < at:
            # Before the function that holds the first use, and the comment that goes with it.
            masked, depth, last, start = blank_all(text), 0, 0, 0
            for m in re.finditer(r"^(?:\}.*|#include .*|#endif.*|[^\s#].*;[ \t]*)\n", masked[:used], re.M):
                depth += masked.count("{", last, m.end()) - masked.count("}", last, m.end())
                last = m.end()
                start = m.end() if not depth else start
            texts[rel] = text[:start] + "\n" + declaration(name, prototype) + "\n" + text[start:]
        return texts

    def solve_definition(self, rel, label, second, write):
        name, row = self.name_of(label), self.header_of(label)
        header, old = row if row else (None, None)
        text = self.texts[rel]
        prototype = me.definition_prototype(second, text)
        prototype = prototype[0], prototype[1] or ["void"]
        users, inc, _ = self.users(label, ())
        others = [r for r in users if r != rel]
        choices = [("the header stays", {})]
        if header:
            whole = (ROOT / "include" / header).read_text()
            line = self.sources.existing[self.sources.symbol(label)][1]
            typed = whole.replace(line, declaration(name, prototype))
            tags = sorted({t for p in [prototype[0], *prototype[1]] for t in re.findall(r"\b[A-Z]\w*\b", p)} - {"Vec4A"})
            if others:
                homes = [h for t in tags for h in self.type_homes(t) if h != header]
                forward = sorted({f"struct {t};" for p in prototype[1] for t in re.findall(r"\bstruct\s+(\w+)", p)})
                more = "".join(f'#include "{h}"\n' for h in homes if f'"{h}"' not in typed)
                more += "".join("\n" + line + "\n" for line in forward if line not in typed)
                typed = typed.replace('#include "common.h"\n', '#include "common.h"\n' + more, 1)
                choices.append(("the header has its types", {header: typed}))
                neutral_line = neutral(prototype)
                if neutral_line:
                    choices.append(("the header has neutral types", {header: whole.replace(line, declaration(name, neutral_line))}))
            else:
                choices.append(("not in the header", {header: whole.replace(line + "\n", "")}))
        why = []
        for about, files in choices:
            new = self.by_name(rel, label, name, second, prototype, old, about == "not in the header" or not header)
            shared = self.shared_edited(label, prototype, old, inc, {}) if files and shape(prototype) != shape(old or prototype) else {}
            if new is None or shared is None:
                why.append("a call does not fit")
                continue
            files = {**files, **shared}
            include = Include(self.cc, files) if files else None
            bad = "a file that has to stay uses it" if self.touches_left(new) else self.cc.different(rel, self.texts, new, include)
            changed = {rel: new}
            if not bad and files:
                for other in others:
                    changed[other] = {}
                    for path in self.paths(other):
                        t = self.texts[path]
                        for spelling in (label, name) if shape(prototype) != shape(old) and not self.own_views(t, {label, name}) else ():
                            t = t and rewrite_calls(t, spelling, name, old, prototype)
                        changed[other][path] = t
                bad = next((f"{o}: {w}" for o, w in zip(others, self.pool.map(
                    lambda o: "a call does not fit" if None in changed[o].values() else self.cc.different(o, self.texts, changed[o], include),
                    others)) if w), None)
            if include:
                include.drop()
            if bad:
                why.append(f"{about}: {bad}")
                continue
            if write:
                self.write(changed, files)
                if header and header in files:
                    self.sources.existing[self.sources.symbol(label)] = (header, declaration(name, prototype))
            return f"{name}: {about}"
        texts = {path: re.sub(rf"\b{second}\b", f"{name}_r", self.texts[path]) for path in self.paths(rel)}
        if write:
            self.write({rel: texts}, {})
        return f"{name}_r: " + "\n      ".join(str(w)[:230] for w in why)

    def write(self, changed, files):
        for texts in changed.values():
            for path, text in texts.items():
                if text != self.texts[path]:
                    self.texts[path] = text
                    self.dirty.add(path)
        for path, text in files.items():
            (ROOT / "include" / path).write_text(text)
            if path.endswith(".inc"):
                self.shared["include/" + path] = text
        self.cc.headers_changed()
        self.save()


class Past:
    """include/ as it was in a commit."""

    def __init__(self, compiler, commit):
        self.stamp, self.path = commit, compiler.work / "past/include"
        self.path.parent.mkdir()
        archive = subprocess.run(["git", "archive", commit, "include"], cwd=ROOT, capture_output=True, check=True).stdout
        subprocess.run(["tar", "-x", "-C", str(self.path.parent)], input=archive, check=True)


def compare_since(commit, wanted):
    """Compile every file as it was in COMMIT and as it is now, for all versions. The number of files that differ."""
    tidy = Tidy(Compiler())
    past = Past(tidy.cc, commit)
    known = set(subprocess.run(["git", "ls-tree", "-r", "--name-only", commit, "src"], cwd=ROOT, capture_output=True, text=True).stdout.split())

    def one(rel):
        before = {path: subprocess.run(["git", "show", f"{commit}:{path}"], cwd=ROOT, capture_output=True, text=True,
                                       errors="surrogateescape").stdout for path in tidy.paths(rel) if path in known}
        if set(before) != set(tidy.paths(rel)):
            return "it has other version files"
        return tidy.cc.different(rel, before, {path: tidy.texts[path] for path in tidy.paths(rel)}, None, past)
    files = wanted or tidy.sources.files
    bad = 0
    for rel, found in zip(files, tidy.pool.map(one, files)):
        if found:
            bad += 1
            print(f"{rel}: {found if isinstance(found, str) else ' '.join(sorted(found))}", flush=True)
    print(f"{len(files)} files in all versions, {bad} compile to other code than in {commit}")
    return bad


def add_include(text, header):
    first = re.search(r"^#include [^\n]*\n(?:#include [^\n]*\n)*", text, re.M)
    at = first.end() if first else 0
    return text[:at] + f'#include "{header}"\n' + text[at:]


def main():
    args = sys.argv[1:]
    skip = set(args[args.index("--not") + 1].split(",")) if "--not" in args else set()
    wanted = [a for i, a in enumerate(args) if not a.startswith("--") and (not i or args[i - 1] not in ("--not", "--leave"))]
    if "--since" in args:
        commit = args[args.index("--since") + 1]
        sys.exit(1 if compare_since(commit, [a for a in args if a.endswith(".c")]) else 0)
    if "--definitions" in args:
        tidy = Definitions(Compiler())
        for rel, label, second in tidy.found():
            if not wanted or tidy.name_of(label) in wanted:
                print(f"{rel}: {tidy.solve_definition(rel, label, second, '--write' in args)}", flush=True)
        return
    tidy = Tidy(Compiler())
    gone = left = 0
    for label, _ in sorted(tidy.labels().items(), key=lambda row: (-row[1], row[0])):
        if wanted and not {label, tidy.name_of(label)} & set(wanted) or tidy.name_of(label) in skip:
            continue
        a, b, notes = tidy.solve(label, "--headers" in args, "--write" in args)
        gone, left = gone + a, left + b
        print(f"{tidy.name_of(label)}: {a} gone, {b} left", flush=True)
        for rel, why in notes.items():
            print(f"    {rel}: {why if isinstance(why, str) else ' '.join(sorted(why))}"[:260])
    print(f"{gone} aliases {'gone' if '--write' in args else 'could go'}, {left} left")


if __name__ == "__main__":
    main()
