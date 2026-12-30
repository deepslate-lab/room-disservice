# Rebuilds maps without compiling, side by side: .\Maps.ps1 hotel5 room
$p = $PSScriptRoot
$jobs = foreach ($m in $args) {
    [pscustomobject]@{ Name = $m; P = Start-Process 'D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' -PassThru -WindowStyle Hidden -ArgumentList "`"$p\RoomDisservice.uproject`" -run=pythonscript -script=`"$p\Content\Python\build_$m.py`" -unattended -nosplash -AllowCommandletRendering -ABSLOG=`"$p\Saved\Logs\map_$m.log`"" }
}
foreach ($j in $jobs) {
    if (-not $j.P.WaitForExit(500000)) { $j.P.Kill(); "$($j.Name) timed out" }
    Select-String "$p\Saved\Logs\map_$($j.Name).log" -Pattern 'ROOM saved|LogPython: Error' | Select-Object -First 12 | ForEach-Object Line
}
