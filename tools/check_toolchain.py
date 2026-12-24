#!/usr/bin/env python3
"""
Check that the compilers in toolchain/ are the ones that the build was made with.

  python3 tools/check_toolchain.py            # compare with config/toolchain.sha256
  python3 tools/check_toolchain.py --write    # make the list again from this toolchain/

The compilers are not in this repository (docs/build/toolchain.md). The list lets anybody check a copy of them from any
place: a mirror, a backup. It has the programs and libraries of the four compilers that are downloaded. The fifth,
ps2dev-gcc323, is built from public source, whose checksums tools/gcc323.py checks.

A text file counts as the same with Windows line ends, which git may write.
"""
import argparse
import hashlib
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LIST = ROOT / "config/toolchain.sha256"
FOLDERS = (
    "sn-prodg-24/local/sce/ee/gcc/bin",
    "sn-prodg-24/local/sce/ee/gcc/ee",
    "sn-prodg-24/local/sce/ee/gcc/lib",
    "sn-prodg-3.01/usr/local/sce/ee/gcc/bin",
    "sn-prodg-3.01/usr/local/sce/ee/gcc/ee",
    "sn-prodg-3.01/usr/local/sce/ee/gcc/lib",
    "ee-gcc-2.9-991111-01",
    "ee-as-dtls13010",
)
HEAD = """\
# SHA-256 of the compilers in toolchain/. Written and checked by tools/check_toolchain.py.
# sn-prodg-24: github.com/AngheloAlf/sce_ps2_sdk_24 at 5c8bdf31f6bdd82ba4456413594198b5bd469f43
# sn-prodg-3.01: github.com/AngheloAlf/SN-Systems-ProDG_for_PS2_3.01 at d74f6fe08d24e7cf0df48cb570d85ad04db167c5
# ee-gcc-2.9-991111-01, ee-as-dtls13010: tools/setup_compilers.sh, from github.com/decompme/compilers
"""


def digest(data: bytes) -> str:
    if b"\0" not in data:
        data = data.replace(b"\r\n", b"\n")
    return hashlib.sha256(data).hexdigest()


def measure(toolchain: Path) -> dict[str, str]:
    """Path below toolchain/ to checksum, for each file of FOLDERS that is there."""
    files = (p for folder in FOLDERS for p in (toolchain / folder).rglob("*") if p.is_file())
    return {p.relative_to(toolchain).as_posix(): digest(p.read_bytes()) for p in files}


def read_list(text: str) -> dict[str, str]:
    rows = (line.split("  ", 1) for line in text.splitlines() if line and not line.startswith("#"))
    return {path: value for value, path in rows}


def problems(want: dict[str, str], have: dict[str, str]) -> list[str]:
    """What is missing or different. A file that the list does not have is no problem."""
    found = []
    for path, value in want.items():
        if path not in have:
            found.append(f"missing: {path}")
        elif have[path] != value:
            found.append(f"different: {path}")
    return found


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--write", action="store_true", help="make the list again from this toolchain/")
    parser.add_argument("--toolchain", type=Path, default=ROOT / "toolchain", help="another folder to check")
    args = parser.parse_args()
    have = measure(args.toolchain)
    if args.write:
        empty = [folder for folder in FOLDERS if not any(path.startswith(folder + "/") for path in have)]
        if empty:
            print("*** not written, these are not here: " + ", ".join(empty))
            return 1
        LIST.write_text(HEAD + "".join(f"{have[path]}  {path}\n" for path in sorted(have)))
        print(f"wrote {len(have)} checksums")
        return 0
    want = read_list(LIST.read_text())
    found = problems(want, have)
    for line in found[:20]:
        print(line)
    if found:
        print(f"*** {len(found)} of {len(want)} compiler files are missing or different (docs/build/toolchain.md)")
        return 1
    print(f"{len(want)} compiler files are the right ones")
    return 0


if __name__ == "__main__":
    sys.exit(main())
