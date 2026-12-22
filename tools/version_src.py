#!/usr/bin/env python3
"""
A shared file as another version builds it, and version-specific C (docs/build/versions.md, "Shared and
version-specific C").

  python3 tools/version_src.py build --version jp              # build-sn/versions/jp/src/**/obj.o
  python3 tools/version_src.py try --version jp FUNC cand.c     # one candidate: its verdict on jp
  python3 tools/version_src.py try --version jp FUNC            # the shared C itself, without jp's own definition

Every function has one C source, shared by every version: its file under src/. A version differs from it in two ways:

  - The shared file asks for the version: `#if defined(VERSION_JP)`, in the file or in a header it includes
    (enums/text_id.h, structs/memcard.h). Such a file is compiled once more for each version, with VERSION_<KEY>
    defined. version_files() finds these files by themselves; there is no list to keep.
  - The version has its own definition of a function, where too much of the code differs, in

      src/versions/<K>/<path of the shared file without .c>/<function>.c

    where <K> is the version's key, or us_pal_v1 for a function that US and PAL v1.00 have in the same form
    (tools/versions.py, COMMON_FOLDERS). The file holds that function's definition alone (and any declaration it
    needs that the shared file lacks). It is built the way retail built that function: inside its own translation
    unit. The shared file is compiled with each of the version's definitions put in place of the shared ones.

Both go through the same pipeline and the same flags as the shared file (tools/try_func.py's build(),
config/file_cflags.txt by the shared file's path), so a version can never build a function with options or a context
its object did not have. tools/version_check.py then checks the result against the version's bytes; `copy` there means
a version-specific definition the shared C does not need (the check fails). To find those, a file that asks for the
version and has definitions of its own is also built without them, in build-sn/versions/<K>/shared/.

Run it inside the build container on a Mac (`bash tools/docker/run.sh python tools/version_src.py ...`).
"""
import argparse
import collections
import functools
import os
import re
import shutil
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
os.chdir(ROOT)
sys.path.insert(0, str(ROOT / "tools"))
import versions  # noqa: E402


ASKS = re.compile(r"^[ \t]*#[ \t]*(?:el)?if.*\bVERSION_[A-Z]", re.M)
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"]+)"', re.M)


@functools.lru_cache(None)
def asks_version(path):
    """Whether the file, or a file it includes, tests a VERSION_ macro."""
    text = (ROOT / path).read_text(errors="replace")
    if ASKS.search(text):
        return True
    for name in INCLUDE.findall(text):
        for found in (Path("include") / name, Path(path).parent / name):
            if (ROOT / found).exists():
                if found.as_posix() != path and asks_version(found.as_posix()):
                    return True
                break
    return False


def version_files(v):
    """{shared file: {function: version-specific file}} of the files that version V has an object of its own for."""
    if v.primary:
        return {}
    out = {}
    for p in sorted((ROOT / "src").rglob("*.c")):
        src = p.relative_to(ROOT).as_posix()
        if not src.startswith(("src/versions/", "src/data/", "src/libgcc/")) and asks_version(src):
            out[src] = {}
    for name, path in overrides(v).items():
        out.setdefault(shared_file(v, path).as_posix(), {})[name] = str(path)
    return out


def overrides(v):
    """{function: version-specific file} for version V, from its folder and those it shares with other versions."""
    out = {}
    for root in versions.source_folders(v):
        for p in sorted(root.rglob("func_*.c")) if root.exists() else []:
            if p.stem in out:
                sys.exit(f"{v.key} has {p.stem} twice: {out[p.stem].relative_to(ROOT)} and {p.relative_to(ROOT)}")
            out[p.stem] = p
    return out


def path_in_folder(path):
    """src/versions/<folder>/game/ui/pause/func_X.c -> game/ui/pause/func_X.c"""
    return Path(*path.relative_to(ROOT / "src/versions").parts[1:])


def shared_file(v, path):
    """The shared file a version-specific file stands in for."""
    return Path("src") / (str(path_in_folder(path).parent) + ".c")


def spliced(v, src, funcs):
    """SRC's text with each of FUNCS' version-specific definitions in place of the shared one."""
    import try_func
    lines = src.read_text(errors="replace").splitlines()
    spans = []
    extra = []
    for name, path in funcs.items():
        if name.startswith(f"func_{v.tag}_"):       # code only this version has: added at the end
            extra += path.read_text().rstrip("\n").splitlines()
            continue
        seg, s, first, last = try_func.find_stub(name)
        if Path(s).as_posix() != src.as_posix():
            sys.exit(f"{path}: {name} is defined in {s}, not {src}")
        spans.append((first, last, path.read_text().rstrip("\n").splitlines()))
    for first, last, body in sorted(spans, reverse=True):
        lines[first:last + 1] = body
    # Headers with a value per version (enums/text_id.h) pick it by this.
    return "\n".join([f"#define VERSION_{v.key.upper()} 1"] + lines + extra) + "\n"


def segment_of(src):
    import libgcc_units
    for seg, srcs in libgcc_units.SEGMENT_SOURCES.items():
        if src.as_posix() in [Path(s).as_posix() for s in srcs]:
            return seg
    return "text"


def build_file(key, src, funcs, work):
    """Compile SRC with FUNCS ({name: path}) spliced in, into WORK/obj.o. Returns (src, error or None)."""
    import try_func
    v = versions.get(key)
    text = spliced(v, Path(src), {n: Path(p) for n, p in funcs.items()})
    n = len(Path(src).read_text(errors="replace").splitlines())
    obj = try_func.build(next(iter(funcs), src), segment_of(Path(src)), Path(src), 0, n - 1, text, Path(work))
    if obj is None:
        return src, (Path(work) / "log.txt").read_text(errors="replace")[-2000:]
    return src, None


def objects_dir(v):
    return ROOT / "build-sn/versions" / v.key / "src"


def shared_dir(v):
    return ROOT / "build-sn/versions" / v.key / "shared"


def build(v, only=None):
    files = version_files(v)
    if only:
        files = {src: funcs for src, funcs in files.items() if set(funcs) & only}
    else:           # no object may outlive its reason
        for d in (objects_dir(v), shared_dir(v)):
            shutil.rmtree(d, ignore_errors=True)
    from toolchain import start_wineserver
    start_wineserver()
    jobs = [(v.key, src, funcs, str(objects_dir(v) / src[:-2])) for src, funcs in files.items()]
    without = [(v.key, src, {}, str(shared_dir(v) / src[:-2])) for src, funcs in files.items()
               if funcs and asks_version(src)]
    bad = 0
    with ProcessPoolExecutor(os.cpu_count() or 4) as ex:
        built = list(ex.map(build_file, *zip(*(jobs + without)))) if jobs else []
    for src, err in built[:len(jobs)]:
        if err:
            bad += 1
            print(f"*** {src} as {v.key} builds it failed to build:\n{err}")
    failed = sum(1 for _, err in built[len(jobs):] if err)
    print(f"{v.key}: {len(jobs) - bad} of {len(jobs)} files built for this version; {len(without)} of them also without"
          f" its own definitions" + (f" ({failed} do not compile so)" if failed else ""))
    return bad == 0


_TABLES = {}


def try_one(v, name, cand):
    """Splice CAND in as NAME's version-specific definition (with the version's others) and check it. Without a CAND
    it is the shared C that is checked."""
    import try_func
    import version_check as vc
    if name.startswith(f"func_{v.tag}_"):
        src = shared_file(v, overrides(v)[name])
    else:
        seg, src, first, last = try_func.find_stub(name)
    funcs = {n: str(p) for n, p in overrides(v).items() if shared_file(v, p) == Path(src)}
    funcs.pop(name, None)
    if cand:
        funcs[name] = str(cand)
    work = ROOT / "build-sn/versions" / v.key / "try" / name
    _, err = build_file(v.key, str(src), funcs, str(work))
    if err:
        return "COMPILE " + err.strip().splitlines()[-1][:200]
    vc.EXTRA_OBJECTS[name] = str(work / "obj.o")
    e = vc.entries_by_name(v).get(name)
    if e is None:
        return "no such function in " + v.key
    if v.key not in _TABLES:
        _TABLES[v.key] = vc.Table(v)
    status, close, note = vc.check_one(v, _TABLES[v.key], name, "src/versions/" + v.key, e)
    return note


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("command", choices=("build", "try"))
    ap.add_argument("args", nargs="*")
    ap.add_argument("--version", required=True)
    a = ap.parse_args()
    v = versions.get(a.version)
    if a.command == "build":
        sys.exit(0 if build(v, set(a.args) or None) else 1)
    print(f"{a.args[0]}: {try_one(v, a.args[0], a.args[1] if len(a.args) > 1 else None)}")


if __name__ == "__main__":
    main()
