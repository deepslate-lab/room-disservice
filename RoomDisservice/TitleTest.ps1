# Presses the buttons on the title screen by itself and checks that Host really opens the hotel. -Shots saves pictures.
param([switch]$Packaged, [switch]$Shots)
$p = $PSScriptRoot; $log = "$p\Saved\Logs\title.log"; Remove-Item $log -ErrorAction SilentlyContinue
$bin = 'D:\Epic Games\UE_5.9\Engine\Binaries\Win64'; $exe = "$bin\UnrealEditor-Cmd.exe"; $project = "`"$p\RoomDisservice.uproject`""; $look = '-nullrhi'
if ($Shots) { $exe = "$bin\UnrealEditor.exe"; $look = '-windowed -ResX=960 -ResY=540 -WinX=20 -WinY=40 -RoomShots' }
if ($Packaged) { $exe = "$p\Packaged\Windows\RoomDisservice\Binaries\Win64\RoomDisservice.exe"; $project = '' }
$q = Start-Process $exe -PassThru -WindowStyle $(if ($Shots) { 'Normal' } else { 'Hidden' }) -ArgumentList "$project -game -RoomTitleTest -RoomNoSave -RoomNoMic $look -nosound -unattended -nosplash -noloadingscreen -ABSLOG=`"$log`" -ExecCmds=`"t.MaxFPS 60`""
$end = (Get-Date).AddSeconds(90)
while ((Get-Date) -lt $end -and -not $q.HasExited -and -not ((Test-Path $log) -and (Select-String $log -Pattern 'Phase 4' -Quiet))) { Start-Sleep 1 }
Start-Sleep 2; if (-not $q.HasExited) { $q.Kill() }
Select-String $log -Pattern 'ROOMTEST|Fatal|Ensure condition' | ForEach-Object { $_.Line -replace '^.*Display: ', '' }
if (Select-String $log -Pattern 'Phase 4' -Quiet) { 'ROOMTEST PASS Host opens the hotel with its sign closed' } else { 'ROOMTEST FAIL Host opens the hotel' }
