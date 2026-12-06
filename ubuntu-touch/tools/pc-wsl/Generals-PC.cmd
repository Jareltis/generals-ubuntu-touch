@echo off
rem Starts the port inside WSL (see README.md in this folder). Adjust the distribution name and the
rem two paths. Close the game window to quit.
title Generals (port)
wsl.exe -d Ubuntu-24.04 -- env GGC_GAME=/home/me/GeneralsGameCode/build/linux64/Generals/generalsv "GGC_DATA=/mnt/c/Program Files (x86)/Steam/steamapps/common/Command and Conquer Generals" bash /home/me/GeneralsGameCode/ubuntu-touch/tools/pc-wsl/play.sh %*
if errorlevel 1 pause
