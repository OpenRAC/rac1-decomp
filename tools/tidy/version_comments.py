#!/usr/bin/env python3
"""
Give each function under src/versions a comment that points to the shared function.

  python3 tools/tidy/version_comments.py            # dry run: show counts
  python3 tools/tidy/version_comments.py --write

A version's file holds one function whose code differs from the shared one. The shared function has the comment that
explains it, and a copy of that would go out of date. A file whose function has a comment already stays as it is.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import prune_externs as pe  # noqa: E402
import ratchets  # noqa: E402
import version_src  # noqa: E402
import versions  # noqa: E402

ROOT = pe.ROOT
LABEL = {"pal_v1": "PAL v1.00", "us": "US", "jp": "JP", "us_pal_v1": "US and PAL v1.00"}


def comment(key, shared, own):
    """The comment's text. own: the function exists in this version only."""
    if own:
        return f"/* Only in {LABEL[key]}, with the code of {shared}. */\n"
    line = f"/* The {LABEL[key]} version. The shared one, in {shared}, says what it does. */\n"
    return line if len(line) <= 121 else line.replace(", says what", ",\n   says what")


def main():
    write, total = "--write" in sys.argv, 0
    for key in ("pal_v1", "us", "jp"):
        v = versions.get(key)
        for name, path in version_src.overrides(v).items():
            text = path.read_text()
            if ratchets.uncommented_functions(text) != 1:
                continue
            # The function is the last thing in the file; its head starts after the last blank line or } before it.
            lines = text.split("\n")
            head = next(i for i, line in enumerate(lines)
                        if line[:1].isalpha() and "(" in line and not line.startswith(("extern", "typedef", "struct {"))
                        and ";" not in line and ratchets.uncommented_functions("\n".join(lines[i:])) == 1
                        and ratchets.uncommented_functions("\n".join(lines[i + 1:])) == 0)
            folder = path.relative_to(ROOT / "src/versions").parts[0]
            note = comment(folder, version_src.shared_file(v, path).as_posix(), name.startswith(f"func_{v.tag}_"))
            lines[head:head] = note.rstrip("\n").split("\n")
            total += 1
            if write:
                path.write_text("\n".join(lines))
    print(f"{'added' if write else 'would add'} {total} comments")


if __name__ == "__main__":
    main()
