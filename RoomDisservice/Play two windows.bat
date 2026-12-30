@echo off
rem Two small copies on this computer: the left one hosts, the right one joins as a friend.
start "" "D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0RoomDisservice.uproject" "/Game/Maps/Hotel5?listen" -game -windowed -ResX=800 -ResY=450 -WinX=0 -WinY=40
echo Waiting for the first window to be ready...
timeout /t 30 /nobreak >nul
start "" "D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0RoomDisservice.uproject" 127.0.0.1 -game -windowed -ResX=800 -ResY=450 -WinX=820 -WinY=40
