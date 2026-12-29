@echo off
rem Hosts the hotel with Steam invites (Esc, then Invite friends). Steam must be running.
rem Steam will show you as playing "Spacewar": that is Valve's test game, which we borrow until we have our own page.
start "" "D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0RoomDisservice.uproject" "/Game/Maps/Hotel?listen" -game -windowed -ResX=1280 -ResY=720 -ini:Engine:[OnlineSubsystem]:DefaultPlatformService=Steam,[OnlineSubsystemSteam]:bEnabled=True
