# Makes a version friends can run without Unreal, in Packaged\Windows. Takes a while the first time.
$p = $PSScriptRoot; $log = "$p\Saved\Logs\package.log"; $t0 = Get-Date
& 'D:\Epic Games\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat' BuildCookRun "-project=$p\RoomDisservice.uproject" -noP4 -platform=Win64 -clientconfig=Development -build -cook -stage -pak -archive "-archivedirectory=$p\Packaged" -prereqs -nodebuginfo -utf8output *> $log
"exit $LASTEXITCODE after $([int]((Get-Date) - $t0).TotalMinutes) min"
Select-String $log -Pattern 'BUILD SUCCESSFUL|BUILD FAILED|error C\d|Error:|ERROR:' | Select-Object -First 15 | ForEach-Object Line
if (Test-Path "$p\Packaged\Windows") { "size $([math]::Round((Get-ChildItem "$p\Packaged\Windows" -Recurse -File | Measure-Object Length -Sum).Sum / 1MB)) MB" }
# Simple start files for friends.
$w = "$p\Packaged\Windows"
if (Test-Path $w) {
    Copy-Item "$p\How to play.txt" $w -Force
    Set-Content "$w\Host a hotel.bat" "@echo off`r`nrem Friends on the same Wi-Fi can join. Find your address with: ipconfig (IPv4 Address).`r`nstart `"`" `"%~dp0RoomDisservice.exe`" /Game/Maps/Hotel?listen -windowed -ResX=1280 -ResY=720"
    Set-Content "$w\Join a friend.bat" "@echo off`r`nset /p HOST=Type the host's IPv4 address and press Enter: `r`nstart `"`" `"%~dp0RoomDisservice.exe`" %HOST% -windowed -ResX=1280 -ResY=720"
    Set-Content "$w\Play with Steam.bat" "@echo off`r`nrem Steam must be running. It will show you as playing Spacewar, Valve's test game.`r`nrem Host: press Esc, then Invite friends. Friends: start this file too, then accept the invite.`r`nstart `"`" `"%~dp0RoomDisservice.exe`" /Game/Maps/Hotel?listen -windowed -ResX=1280 -ResY=720 -ini:Engine:[OnlineSubsystem]:DefaultPlatformService=Steam,[OnlineSubsystemSteam]:bEnabled=True"
}
