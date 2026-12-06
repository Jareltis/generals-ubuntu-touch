#!/bin/bash
# Play the port on a Windows PC inside WSL2 (shown through WSLg), for example over the LAN against a
# phone running the same build. Mouse and keyboard as on any desktop.
#
#   GGC_GAME       the desktop build of the game (a "generalsv" built for x86-64 Linux)
#   GGC_DATA       folder with your game data (the *.big files and the Data folder), for example
#                  /mnt/c/Program Files (x86)/Steam/steamapps/common/Command and Conquer Generals
#   GGC_PC_HOME    where the game keeps its settings and saves (default ~/.local/share/generals-pc)
#
# For LAN games WSL has to see the home network: see README.md in this folder (mirrored networking
# and a firewall rule). Both sides of a LAN game must run the same build of the port.
# usage: play.sh [game arguments, default: -win -xres 1600 -yres 900]
set -u
GAME=${GGC_GAME:?set GGC_GAME to the desktop build of the game}
DATA=${GGC_DATA:?set GGC_DATA to the folder with your game data}
[ -x "$GAME" ] || { echo "no program at $GAME"; exit 1; }
[ -e "$DATA/INI.big" ] || { echo "no game data in $DATA"; exit 1; }
if pgrep -x generalsv > /dev/null; then echo "the game is already running"; exit 1; fi

export HOME=${GGC_PC_HOME:-$HOME/.local/share/generals-pc}
mkdir -p "$HOME/.local/share/Command and Conquer Generals Data"
export XDG_RUNTIME_DIR=/mnt/wslg/runtime-dir WAYLAND_DISPLAY=wayland-0 SDL_VIDEO_DRIVER=wayland
export PULSE_SERVER=unix:/mnt/wslg/PulseServer ALSOFT_DRIVERS=pulse
# the GPU of the PC through WSL's D3D12 driver
export LD_LIBRARY_PATH=/usr/lib/wsl/lib GALLIUM_DRIVER=d3d12 LIBGL_ALWAYS_SOFTWARE=0
unset GGC_TOUCH_CONTROLS GGC_ROTATE GGC_RENDER_SCALE
cd "$DATA" || exit 1
if [ $# -eq 0 ]; then set -- -win -xres 1600 -yres 900; fi
echo "LAN address of this PC: $(ip route get 1.1.1.1 2>/dev/null | sed -n 's/.* src \([0-9.]*\).*/\1/p')"
exec "$GAME" "$@" > "$HOME/generals.log" 2>&1
