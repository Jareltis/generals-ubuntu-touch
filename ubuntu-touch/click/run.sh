#!/bin/sh
# Launcher of the click package. The game data (the *.big files and the Data folder of your own copy
# of the game) is looked up in $GGC_GENERALS_DATA, then in ~/.local/share/generals.ggc-port.
# The log of the last run is ~/.cache/generals.ggc-port.log (the one before: .log.1).
APPDIR=$(cd "$(dirname "$0")" && pwd)
DATA=""
for d in "${GGC_GENERALS_DATA:-}" "$HOME/.local/share/generals.ggc-port"; do
  if [ -n "$d" ] && [ -f "$d/INI.big" ]; then DATA=$d; break; fi
done
mkdir -p "$HOME/.cache"
LOG="$HOME/.cache/generals.ggc-port.log"
[ -f "$LOG" ] && mv -f "$LOG" "$LOG.1"
if [ -z "$DATA" ]; then
  echo "Game data not found. Copy the .big files and the Data folder of your copy of the game to $HOME/.local/share/generals.ggc-port" > "$LOG"
  exit 1
fi
# the port's renderer settings, unless there are some already
mkdir -p "$DATA/Data/INI"
[ -f "$DATA/Data/INI/Bgfx.ini" ] || cp "$APPDIR/Bgfx.ini" "$DATA/Data/INI/Bgfx.ini"

export SDL_VIDEO_DRIVER=wayland
export ALSOFT_DRIVERS=${ALSOFT_DRIVERS:-pulse}
export GGC_ROTATE=${GGC_ROTATE:-auto}
export GGC_TOUCH_CONTROLS=${GGC_TOUCH_CONTROLS:-1}
# Render scale picked in the game's Options menu (TOUCH OPTIONS, "Scale"): the game stores it in its
# Options.ini as TouchRenderScale, in percent, and it applies from the next start.
if [ -z "${GGC_RENDER_SCALE:-}" ]; then
  OPTIONS="${XDG_DATA_HOME:-$HOME/.local/share}/Command and Conquer Generals Data/Options.ini"
  PCT=$(sed -n 's/^TouchRenderScale *= *\([0-9][0-9]*\)[[:space:]]*$/\1/p' "$OPTIONS" 2>/dev/null | head -n 1)
  case "$PCT" in
    100) GGC_RENDER_SCALE=1 ;;
    67) GGC_RENDER_SCALE=0.6667 ;;
    [3-9][0-9]) GGC_RENDER_SCALE=0.$PCT ;;
  esac
fi
export GGC_RENDER_SCALE=${GGC_RENDER_SCALE:-0.6667}
export GGC_SHADOW_MAP_SIZE=${GGC_SHADOW_MAP_SIZE:-512}
export LD_LIBRARY_PATH="$APPDIR/libs"
cd "$DATA" || exit 1
exec "$APPDIR/generalsv" "$@" >> "$LOG" 2>&1
