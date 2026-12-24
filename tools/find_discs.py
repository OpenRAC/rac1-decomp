#!/usr/bin/env python3
"""Get your disc images in baserom/ ready for the build. tools/setup.sh runs this.

    python3 tools/find_discs.py

An image may have any name. The game's executable on the disc tells which version it is, and the image gets the name that
the tools look for (tools/versions.py). From the primary version's disc the executable is copied to baserom/.
"""
import hashlib
from pathlib import Path
import sys

import versions

BASEROM = versions.ROOT / "baserom"


def boot_file(iso: Path) -> tuple[versions.Version, bytes] | None:
    """The version of a disc image and its executable, or None for a disc that this repository does not know."""
    from disc import SECTOR, Disc
    try:
        with Disc(iso) as disc:
            files = {f["name"]: f for f in disc.files()}
            for v in versions.VERSIONS:
                if v.exe in files:
                    boot = disc.read(files[v.exe]["lba"] * SECTOR, files[v.exe]["bytes"])
                    if hashlib.sha1(boot).hexdigest() == v.exe_sha1:
                        return v, boot
    except (ValueError, OSError, KeyError) as error:
        print(f"baserom/{iso.name}: {error}")
    return None


def main() -> None:
    for iso in sorted(p for p in BASEROM.iterdir() if p.suffix.lower() == ".iso"):
        found = boot_file(iso)
        if found is None:
            print(f"baserom/{iso.name}: not a Ratchet & Clank disc that this repository knows (docs/build/versions.md)")
            continue
        v, boot = found
        if iso.name != v.iso and not (BASEROM / v.iso).exists():
            iso.rename(BASEROM / v.iso)
            print(f"baserom/{iso.name} is now baserom/{v.iso}")
        print(f"baserom/{v.iso}: {v.label}")
        if v.primary and not v.exe_path.exists():
            v.exe_path.write_bytes(boot)
            print(f"copied {v.exe} from the disc to {v.exe_path.relative_to(versions.ROOT).as_posix()}")
    primary = next(v for v in versions.VERSIONS if v.primary)
    if not primary.exe_path.exists():
        sys.exit(f"The build needs a copy of your {primary.label} disc: put its .iso file in baserom/ (docs/build/setup.md).")


if __name__ == "__main__":
    main()
