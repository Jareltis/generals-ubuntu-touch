# Playing against a phone from a Windows PC (WSL2)

The port can also run on a Windows PC inside WSL2, which gives a PC opponent for LAN games against a
phone. The original Windows game cannot be used for that (see the main README).

1. Build the port for x86-64 Linux inside WSL (Ubuntu 24.04) the usual way of the GeneralsGameCode
   project, with the same source revision as the phone build, for example:
   `cmake -S . -B build/linux64 -G Ninja -DCMAKE_BUILD_TYPE=Release -DRTS_BUILD_GENERALS=ON
   -DRTS_BUILD_ZEROHOUR=OFF -DRTS_BUILD_OPTION_FFMPEG=ON -DRTS_GAMEMEMORY_ENABLE=OFF
   -DRTS_CRASHDUMP_ENABLE=OFF -DSAGE_USE_SDL3=ON -DSAGE_USE_OPENAL=ON -DGGC_RENDER_BACKEND=bgfx
   -DGGC_BGFX_RENDERER=gles -DSDL_X11=OFF -DSDL_WAYLAND=ON -DBGFX_WITH_WAYLAND=ON` and
   `cmake --build build/linux64 --target g_generals`. (FFmpeg development packages are needed for
   `RTS_BUILD_OPTION_FFMPEG`.)
2. Give WSL the PC's own network addresses: create `%UserProfile%\.wslconfig` with

   ```
   [wsl2]
   networkingMode=mirrored
   ```

   and restart WSL (`wsl --shutdown`).
3. Allow the game's LAN traffic into WSL: run `firewall-rule.ps1` in PowerShell as administrator.
4. Start the game: `GGC_GAME=<path to generalsv> GGC_DATA=<your game data> ./play.sh`.
   `Generals-PC.cmd` shows how to start it from Windows with a double click.

Under WSL the lobby also sends its announcements directly to the players it has heard from,
because broadcasts sent from inside WSL do not reach the network (`GGC_LAN_UNICAST`, see the main
README).
