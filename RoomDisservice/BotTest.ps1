# Several robot players share one hotel and press everything. No windows. Reports crashes and connection trouble.
#   .\BotTest.ps1                          3 players, about the most this laptop can hold
#   .\BotTest.ps1 -Packaged -Players 6     lighter copies, made by Package.ps1
param([int]$Players = 3, [switch]$Packaged, [int]$Seconds = 100, [int]$Speed = 5, [int]$Lag = 30, [int]$Money = 0)
$p = $PSScriptRoot; $all = @()
function Start-Bot($n, $url) {
    $log = "$p\Saved\Logs\bot$n.log"; Remove-Item $log -ErrorAction SilentlyContinue
    $exe = 'D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'; $project = "`"$p\RoomDisservice.uproject`""
    if ($Packaged) { $exe = "$p\Packaged\Windows\RoomDisservice\Binaries\Win64\RoomDisservice.exe"; $project = '' }
    Start-Process $exe -PassThru -WindowStyle Hidden -ArgumentList "$project $url -game -RoomBot -RoomNoSave -RoomSpeed=$Speed -RoomMoney=$Money -nullrhi -nosound -unattended -nosplash -noloadingscreen -Port=7795 -ABSLOG=`"$log`" -ExecCmds=`"t.MaxFPS 30, NetEmulation.PktLag $Lag, NetEmulation.PktLoss 1`""
}
$all += Start-Bot 1 '/Game/Maps/Hotel5?listen'
$end = (Get-Date).AddSeconds(90)
while ((Get-Date) -lt $end -and -not ((Test-Path "$p\Saved\Logs\bot1.log") -and (Select-String "$p\Saved\Logs\bot1.log" -Pattern 'Bringing up level for play took' -Quiet))) { Start-Sleep 1 }
for ($i = 2; $i -le $Players; $i++) { if ((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1MB -lt 1.0) { "only room for $($i - 1) players"; $Players = $i - 1; break }; $all += Start-Bot $i '127.0.0.1:7795'; Start-Sleep 4 }
$min = 99; $stop = (Get-Date).AddSeconds($Seconds)
while ((Get-Date) -lt $stop) { Start-Sleep 5; $min = [math]::Min($min, (Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1MB); if ($min -lt 0.3) { 'stopping: memory nearly full'; break } }
for ($i = 0; $i -lt $all.Count; $i++) { $q = $all[$i]; if ($q.HasExited) { "player $($i + 1) ENDED EARLY, code $($q.ExitCode)" } else { $q.Kill() } }
"lowest free memory $([math]::Round($min, 1)) GB"
for ($i = 1; $i -le $Players; $i++) {
    $bad = @(Select-String "$p\Saved\Logs\bot$i.log" -Pattern 'Fatal|Ensure condition|(?<!HttpListener: |ModelContextProtocol: )Error:|Script Stack|Accessed None|Network Failure|ConnectionTimeout|corrupt')
    "player $i problems: $($bad.Count)"; $bad | Select-Object -First 4 | ForEach-Object { '   ' + $_.Line.Substring(0, [math]::Min(240, $_.Line.Length)) }
    Select-String "$p\Saved\Logs\bot$i.log" -Pattern 'BOT ' | Select-Object -Last 1 | ForEach-Object { '   ' + ($_.Line -replace '^.*?BOT ', '') }
}
Select-String "$p\Saved\Logs\bot1.log" -CaseSensitive -Pattern 'Phase \d|possessed somebody' | Select-Object -Last $(if ($Money) { 60 } else { 8 }) | ForEach-Object { $_.Line -replace '^.*?Display: ', '' }
