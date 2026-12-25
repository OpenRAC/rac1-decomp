#!/usr/bin/env bash
# Everything between a fresh clone and the first build. Put your disc image in baserom/, then:
#
#   bash tools/docker/run.sh bash tools/setup.sh
#
# Without the container: `bash tools/setup.sh`. What is already there stays, so it is safe to run it again.
# docs/build/setup.md has the steps for Windows, macOS and Linux.
set -euo pipefail
cd "$(dirname "$0")/.."
# The container has the Python packages. Without it they go into .venv/, which tools/toolchain.sh puts in PATH.
if ! python -c 'import splat' 2>/dev/null && [ ! -d .venv ]; then
  echo "Making .venv/ with the Python packages..."
  # On Windows `python3` and `python` can be a link to the Microsoft Store that does nothing. `py` is the real one there.
  for python in python3 python "py -3" ""; do
    [ -n "$python" ] || { echo "Python 3.10 or newer not found (docs/build/setup.md)"; exit 1; }
    if $python -c 'import sys; sys.exit(sys.version_info < (3, 10))' >/dev/null 2>&1; then break; fi
  done
  $python -m venv .venv
  pip=.venv/bin/pip
  [ -d .venv/bin ] || pip=.venv/Scripts/pip
  "$pip" install -q -r requirements.txt
fi
. tools/toolchain.sh

# The commits that the build was checked with. .crow/scripts/ci.sh uses the same ones.
mirror() {
  if [ -d "toolchain/$1" ]; then return; fi
  echo "Downloading toolchain/$1..."
  rm -rf "toolchain/$1.part"
  git init -q "toolchain/$1.part"
  # The checksums are of the files as they are in the repository, so no change of line ends.
  git -C "toolchain/$1.part" config core.autocrlf false
  # A repository that is gone makes git ask for a password. Fail instead.
  if ! GIT_TERMINAL_PROMPT=0 git -C "toolchain/$1.part" fetch -q --depth=1 "https://github.com/AngheloAlf/$2" "$3"; then
    echo "*** Could not download $1. If it is gone for good: docs/build/toolchain.md, \"Where the compilers come from\"" >&2
    exit 1
  fi
  git -C "toolchain/$1.part" checkout -q FETCH_HEAD
  mv "toolchain/$1.part" "toolchain/$1"
}

echo "== 1/4 your disc"
python tools/find_discs.py
echo "== 2/4 compilers"
mkdir -p toolchain
mirror sn-prodg-3.01 SN-Systems-ProDG_for_PS2_3.01 d74f6fe08d24e7cf0df48cb570d85ad04db167c5
mirror sn-prodg-24 sce_ps2_sdk_24 5c8bdf31f6bdd82ba4456413594198b5bd469f43
bash tools/setup_compilers.sh
python tools/check_toolchain.py
[ -f toolchain/ps2dev-gcc323/manifest.json ] || python tools/gcc323.py --setup
echo "== 3/4 level code from the disc"
if [ -f baserom/SCES_509.16.iso ]; then
  python tools/overlays.py dump
else
  echo "no baserom/SCES_509.16.iso: the levels are left out"
fi
echo "== 4/4 assembly (1 to 6 minutes)"
bash tools/setup_asm.sh | tail -1
echo "Ready. Now build: bash tools/build_sn.sh (in the container: bash tools/docker/run.sh bash tools/build_sn.sh)"
