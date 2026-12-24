# Sourced by the build scripts: where the SN toolchain lives and how to run it.
#
# The toolchain is 32-bit Windows programs and a few Linux ones
# (tools/linux_program.py). On Windows (Git Bash) the Windows ones run
# directly, anywhere else through Wine; tools/docker/ provides a ready-made
# environment for that. The build needs a current GNU make: SN's own
# make.exe is version 3.77 and too old for Makefile.sn.
# Override either choice with WINE=... or MAKE_SN=... in the environment.
TC=toolchain/sn-prodg-3.01/usr/local/sce/ee/gcc/bin

# Inside OpenRAC this tree is a subdirectory of it (games/rac1 or
# games/rac1/pal): OPENRAC_TOP is the nearest parent with games/rac1/game.json,
# whose shared toolchains/ and .venv/ are used when this tree has none.
OPENRAC_TOP=
_dir=$PWD
while [ "$_dir" != / ]; do
  _dir=$(dirname "$_dir")
  if [ -f "$_dir/games/rac1/game.json" ]; then
    OPENRAC_TOP=$_dir
    break
  fi
done
unset _dir
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*)
    : "${WINE=}"
    if [ -z "${MAKE_SN:-}" ] && ! command -v make >/dev/null 2>&1; then
      echo "GNU make not found. Run: winget install ezwinports.make, then open a new Git Bash (docs/build/setup.md)" >&2
      exit 1
    fi
    : "${MAKE_SN=make -j$(nproc 2>/dev/null || echo 4)}" ;;
  *)
    if [ -z "${WINE+x}" ]; then
      if command -v wine >/dev/null 2>&1; then
        WINE="wine"
      elif command -v wibo >/dev/null 2>&1; then
        WINE="wibo"
      elif [ -x "$PWD/toolchain/wibo" ]; then
        WINE="$PWD/toolchain/wibo"
      elif [ -n "$OPENRAC_TOP" ] && [ -x "$OPENRAC_TOP/toolchains/wibo" ]; then
        WINE="$OPENRAC_TOP/toolchains/wibo"
      elif [ -x "$HOME/.local/bin/wibo" ]; then
        WINE="$HOME/.local/bin/wibo"
      else
        wibo_bin="$PWD/toolchain/wibo"
        mkdir -p "$(dirname "$wibo_bin")"
        echo "Neither wine nor wibo found; downloading wibo..."
        if [ "$(uname -s)" = "Darwin" ]; then
          wibo_url="https://github.com/decompals/wibo/releases/download/1.2.0/wibo-macos"
        else
          wibo_url="https://github.com/decompals/wibo/releases/download/1.2.0/wibo-i686"
        fi
        if curl -sSL -o "$wibo_bin" "$wibo_url" && chmod +x "$wibo_bin"; then
          WINE="$wibo_bin"
        else
          WINE="wine"
        fi
      fi
    fi
    : "${MAKE_SN=make -j$(nproc 2>/dev/null || echo 4)}" ;;
esac

# Add local virtual environment to PATH if present so python/splat tools are available
if [ -d "$PWD/.venv/bin" ]; then
  export PATH="$PWD/.venv/bin:$PATH"
elif [ -d "$PWD/.venv/Scripts" ]; then
  export PATH="$PWD/.venv/Scripts:$PATH"
elif [ -n "$OPENRAC_TOP" ] && [ -d "$OPENRAC_TOP/.venv/bin" ]; then
  export PATH="$OPENRAC_TOP/.venv/bin:$PATH"
fi

# Parallel make starts many Wine processes at once. With no wineserver running
# yet they race to start one and some fail ("wine: chdir to
# /tmp/wine-.../server-...: No such file or directory"), so start it up front
# and keep it alive for a minute between waves. It exits 2 when a server is
# already running, which is fine (and must not trip `set -e` in a caller).
if [ -n "$WINE" ] && [ "$WINE" != "wibo" ] && [[ "$WINE" != *"wibo"* ]] && command -v wineserver >/dev/null 2>&1; then
  wineserver -p60 2>/dev/null || true
fi

# sn PROGRAM.exe ARGS...   run one toolchain program
sn() { $WINE "$@"; }

# make_sn ARGS...          run Makefile.sn with the right make and Wine
case "$(uname -s)" in
  Linux) LINUX_PROGRAM= ;;
  *) LINUX_PROGRAM="python tools/linux_program.py" ;;
esac
make_sn() { $MAKE_SN -f Makefile.sn WINE="$WINE" LINUX_PROGRAM="$LINUX_PROGRAM" "$@"; }
