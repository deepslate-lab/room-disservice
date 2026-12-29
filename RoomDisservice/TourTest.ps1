# One robot walks through every part of the hotel on foot and reports where it gets stuck.
param([switch]$Packaged, [switch]$Shots)
$p = $PSScriptRoot
$log = "$p\Saved\Logs\tour.log"
Remove-Item $log -ErrorAction SilentlyContinue
$exe = 'D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'; $project = "`"$p\RoomDisservice.uproject`""
$look = '-nullrhi'
if ($Shots) { $exe = 'D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'; $look = '-windowed -ResX=960 -ResY=540 -WinX=20 -WinY=40 -RoomShots' }
if ($Packaged) { $exe = "$p\Packaged\Windows\RoomDisservice\Binaries\Win64\RoomDisservice.exe"; $project = '' }
$q = Start-Process $exe -PassThru -WindowStyle $(if ($Shots) { "Normal" } else { "Hidden" }) -ArgumentList "$project /Game/Maps/Hotel -game -RoomBot -RoomTour -RoomNoSave -RoomNoMic $look -nosound -unattended -nosplash -noloadingscreen -ABSLOG=`"$log`" -ExecCmds=`"t.MaxFPS 60`""
if (-not $q.WaitForExit(240000)) { 'timed out'; $q.Kill() }
Select-String $log -Pattern 'TOUR|Fatal error|Ensure condition' | ForEach-Object { $_.Line -replace '^.*Display: ', '' }
