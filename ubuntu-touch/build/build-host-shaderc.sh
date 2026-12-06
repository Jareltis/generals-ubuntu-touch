#!/bin/bash
# Build bgfx's shader compiler (shaderc) for the build machine. The game's shaders are compiled
# during the build, and a cross build cannot run a shaderc built for the phone. Uses the same
# bgfx.cmake revision as the game (cmake/bgfx.cmake).
# Output: $GGC_WORK/host-tools/cmake/bgfx/shaderc   (GGC_WORK defaults to ~/.cache/generals-ut)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=${GGC_WORK:-$HOME/.cache/generals-ut}
REV=$(sed -n 's/^ *GIT_TAG *\([0-9a-f]\{40\}\).*/\1/p' "$HERE/../../cmake/bgfx.cmake" | head -n 1)
[ -n "$REV" ] || { echo "cannot read the bgfx.cmake revision from cmake/bgfx.cmake"; exit 1; }
SRC=$WORK/bgfx.cmake
BLD=$WORK/host-tools
mkdir -p "$WORK"
if [ ! -d "$SRC/.git" ]; then
  git clone https://github.com/bkaradzic/bgfx.cmake.git "$SRC"
fi
git -C "$SRC" fetch --quiet origin
git -C "$SRC" checkout --quiet "$REV"
git -C "$SRC" submodule update --init --recursive --quiet
cmake -S "$SRC" -B "$BLD" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DBGFX_BUILD_TOOLS=ON -DBGFX_BUILD_TOOLS_SHADER=ON \
  -DBGFX_BUILD_TOOLS_GEOMETRY=OFF -DBGFX_BUILD_TOOLS_TEXTURE=OFF -DBGFX_BUILD_EXAMPLES=OFF
cmake --build "$BLD" --target shaderc
echo "host shaderc: $BLD/cmake/bgfx/shaderc"
