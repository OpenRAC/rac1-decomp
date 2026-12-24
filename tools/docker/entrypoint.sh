#!/bin/sh
# Start of the build container. Wine only takes a prefix that belongs to the user who runs it. When that is not root
# (tools/docker/run.sh: Docker on Linux), make a small one of their own: the registry is copied, the files are linked.
set -eu
if [ "$(id -u)" != "$(stat -c %u "$WINEPREFIX")" ]; then
    own=$(mktemp -d)
    cp "$WINEPREFIX"/*.reg "$WINEPREFIX/.update-timestamp" "$own/"
    mkdir "$own/dosdevices"
    ln -s "$WINEPREFIX/drive_c" "$own/drive_c"
    ln -s ../drive_c "$own/dosdevices/c:"
    ln -s / "$own/dosdevices/z:"
    export WINEPREFIX="$own"
    [ -w "${HOME:-/}" ] || export HOME="$own"
fi
exec "$@"
