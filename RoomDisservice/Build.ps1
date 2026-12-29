# Builds the game. The game must be closed. After changing how players or fixtures are put together, rebuild both hotel and room. Add -Map hotel (or room) to rebuild that map afterwards.
param([string]$Map)
$p = $PSScriptRoot
$out = & 'D:\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat' RoomDisserviceEditor Win64 Development "-Project=$p\RoomDisservice.uproject" -WaitMutex 2>&1
$ok = $LASTEXITCODE -eq 0
$out | Select-String 'error|warning C|Result:|Total execution' | Select-Object -First 30 | ForEach-Object Line
if ($ok -and $Map) {
    $q = Start-Process 'D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' -PassThru -WindowStyle Hidden -ArgumentList "`"$p\RoomDisservice.uproject`" -run=pythonscript -script=`"$p\Content\Python\build_$Map.py`" -unattended -nosplash -AllowCommandletRendering -ABSLOG=`"$p\Saved\Logs\room.log`""
    if (-not $q.WaitForExit(1200000)) { $q.Kill(); 'map build timed out' }
    Select-String "$p\Saved\Logs\room.log" -Pattern 'ROOM saved|LogPython: Error|Traceback|Exception' | ForEach-Object Line
}
if (-not $ok) { exit 1 }
