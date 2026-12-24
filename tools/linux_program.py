#!/usr/bin/env python3
"""Run one of the toolchain's 32-bit Linux programs on any system.

    python tools/linux_program.py PROGRAM ARGS...

Most of the toolchain is Windows programs, but four are Linux programs: ee-gcc 2.9-991111-01, the assembler of
DTL-S13010, GNU as 2.10-ee and the GCC 3.2.3 frontend. Linux runs them directly. Windows and macOS cannot, so there they
run in the build container (Podman or Docker). File names have to be relative to the repository.
"""
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
PUBLISHED_IMAGE = "git.openrac.dev/openrac/rac1-build:1.1"  # the same as in tools/docker/run.sh


def container_prefix() -> list[str]:
    """The start of a command line that runs the rest in the build container, with the repository at /work."""
    cli = os.environ.get("CONTAINER_CLI") or shutil.which("podman") or shutil.which("docker")
    if not cli:
        raise RuntimeError("This file needs a Linux compiler. Install Podman or Docker; see docs/build/setup.md.")
    image = os.environ.get("RAC1_BUILD_IMAGE")
    if not image:
        image = "localhost/rac1-build:latest" if "podman" in Path(cli).name else "rac1-build:latest"
        if subprocess.run([cli, "image", "inspect", image], capture_output=True).returncode:
            image = PUBLISHED_IMAGE
    return [cli, "run", "--rm", "--init", "--platform", "linux/386", "-v", ROOT.as_posix() + ":/work", "-w", "/work",
            image]


def prefix() -> list[str]:
    """What to put before a Linux program's command line on this system."""
    return [] if sys.platform == "linux" else container_prefix()


if __name__ == "__main__":
    try:
        raise SystemExit(subprocess.call([*prefix(), *sys.argv[1:]], cwd=ROOT))
    except (RuntimeError, OSError) as error:
        raise SystemExit(str(error))
