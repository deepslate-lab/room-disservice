# Plays by itself at high speed with nobody touching anything, to catch crashes over many nights. No window.
param([int]$Speed = 12, [int]$Seconds = 150, [switch]$Saves, [int]$Money = 0, [string]$Tag = 'soak')
$p = $PSScriptRoot; $log = "$p\Saved\Logs\$Tag.log"
Remove-Item $log -ErrorAction SilentlyContinue
$save = if ($Saves) { '' } else { '-RoomNoSave' }
$q = Start-Process 'D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' -PassThru -WindowStyle Hidden -ArgumentList "`"$p\RoomDisservice.uproject`" /Game/Maps/Hotel5?listen -game -nullrhi -nosound -unattended -nosplash -noloadingscreen $save -RoomSpeed=$Speed $(if ($Money) { "-RoomMoney=$Money" }) -Port=7790 -ABSLOG=`"$log`" -ExecCmds=`"t.MaxFPS 60`""
$early = $q.WaitForExit($Seconds * 1000)
if ($early) { "ENDED EARLY, code $($q.ExitCode)" } else { $q.Kill() }
$lines = Select-String $log -Pattern 'Phase \d|Loaded hotel|Fatal|Ensure|(?<!HttpListener: |ModelContextProtocol: )Error:|Script Stack|Accessed None' | ForEach-Object { $_.Line -replace '^\[.*?\]\[.*?\]', '' }
"nights played: $(@($lines -match 'Phase 3').Count), problems: $(@($lines -match 'Fatal|Ensure|(?<!HttpListener: |ModelContextProtocol: )Error:|Script Stack|Accessed None').Count)"
$lines | Select-Object -Last 14
