@echo off
rem Just for looking round the hotel: no guests, no clock, nothing is saved.
start "" "D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0RoomDisservice.uproject" /Game/Maps/Hotel5 -game -RoomWalk
