@echo off
rem Joins a hotel on the same Wi-Fi. The host finds their address with: ipconfig (IPv4 Address).
set /p HOST=Type the host's IPv4 address and press Enter: 
start "" "D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0RoomDisservice.uproject" %HOST% -game -windowed -ResX=1280 -ResY=720
