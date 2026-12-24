#!/usr/bin/env bash
# Run a command inside the rac1-build container (see Dockerfile next to this
# file), with the repository mounted at the same path it has on the host so
# paths in logs and tool output line up. Builds the image on first use.
#
#   bash tools/docker/run.sh bash tools/setup_asm.sh
#   bash tools/docker/run.sh bash tools/build_sn.sh
set -euo pipefail
repo=$(cd "$(dirname "$0")/../.." && pwd)
# Inside OpenRAC (a parent directory with games/rac1/game.json, at any
# depth: games/rac1 or games/rac1/pal), mount the whole of OpenRAC instead,
# so the shared editor/, baserom/ and toolchains/ at its top level are
# visible in the container at the same paths.
mount=$repo
dir=$repo
while [ "$dir" != / ]; do
  dir=$(dirname "$dir")
  if [ -f "$dir/games/rac1/game.json" ]; then
    mount=$dir
    break
  fi
done
CONTAINER_CLI="${CONTAINER_CLI:-}"
if [ -z "$CONTAINER_CLI" ]; then
  if command -v podman >/dev/null 2>&1; then
    CONTAINER_CLI="podman"
  elif command -v docker >/dev/null 2>&1; then
    CONTAINER_CLI="docker"
  else
    echo "Error: neither podman nor docker found. Install one: docs/build/setup.md" >&2
    exit 1
  fi
fi
if ! $CONTAINER_CLI info >/dev/null 2>&1; then
  echo "Error: '$CONTAINER_CLI info' fails. Is it running? Start Docker Desktop, or run 'podman machine start'." >&2
  exit 1
fi
cli_name=$(basename "${CONTAINER_CLI%% *}" .exe)

PUBLISHED_IMAGE="${RAC1_BUILD_IMAGE:-git.openrac.dev/openrac/rac1-build:1.1}"
LOCAL_IMAGE="rac1-build:latest"
[ "$cli_name" = podman ] && LOCAL_IMAGE="localhost/$LOCAL_IMAGE"

if [ -z "${RAC1_BUILD_IMAGE:-}" ] && $CONTAINER_CLI image inspect "$LOCAL_IMAGE" >/dev/null 2>&1; then
  image="$LOCAL_IMAGE"
elif $CONTAINER_CLI image inspect "$PUBLISHED_IMAGE" >/dev/null 2>&1; then
  image="$PUBLISHED_IMAGE"
else
  echo "Downloading the build container $PUBLISHED_IMAGE (only the first time)..." >&2
  if $CONTAINER_CLI pull --platform linux/386 "$PUBLISHED_IMAGE" >&2; then
    image="$PUBLISHED_IMAGE"
  else
    echo "That failed. Building it here instead (a few minutes, more on an ARM Mac)..." >&2
    (cd "$repo" && $CONTAINER_CLI build --platform linux/386 -t "$LOCAL_IMAGE" -f tools/docker/Dockerfile .) >&2
    image="$LOCAL_IMAGE"
  fi
fi

opts=()
[ -t 0 ] && [ -t 1 ] && opts+=(-it)
# SELinux systems (Fedora) do not let a container read a mount otherwise.
[ "$cli_name" = podman ] && opts+=(--security-opt label=disable)
# The files that the build writes have to belong to you. Podman, rootless Docker and Docker Desktop on macOS and Linux see
# to that. Else Docker writes as root on Linux and WSL, so there the container gets your user.
if [ "$cli_name" = docker ] && [ "$(uname -s)" = Linux ] && [ "$(id -u)" != 0 ]; then
  if kind=$($CONTAINER_CLI info --format '{{.OperatingSystem}} {{.SecurityOptions}}' 2>/dev/null); then
    grep -qi microsoft /proc/version && kind=${kind/Docker Desktop/WSL}
    case "$kind" in
      *rootless* | *"Docker Desktop"*) ;;
      *) opts+=(--user "$(id -u):$(id -g)") ;;
    esac
  fi
fi
# Git Bash: the programs want C:/... for the folder here, and no change to the paths in the container.
source=$mount
case "$(uname -s)" in
  MINGW* | MSYS*)
    source=$(cygpath -m "$mount")
    export MSYS_NO_PATHCONV=1 MSYS2_ARG_CONV_EXCL='*' ;;
esac

# ${a[@]+...}: bash 3.2 (macOS) treats an empty array as unset under set -u.
# --init: a tiny init as PID 1 reaps orphaned processes. Without it the
# command is PID 1, and a long Python run that starts thousands of Wine
# processes (gen_progress_report.py compiling every overlay file) never
# reaps the orphans; process creation then fails partway through with
# Wine's "Not enough space".
exec $CONTAINER_CLI run --rm --init ${opts[@]+"${opts[@]}"} --platform linux/386 -v "$source:$mount" -w "$repo" "$image" "$@"
