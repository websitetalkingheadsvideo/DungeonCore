@echo off
set "UE=C:\Program Files\Epic Games\UE_5.8"
call "%UE%\Engine\Build\BatchFiles\Build.bat" DungeonCoreEditor Win64 Development -Project="E:\Dungeon Core\DungeonCore\DungeonCore.uproject" -WaitMutex
echo BUILD_EXIT_CODE=%ERRORLEVEL%
