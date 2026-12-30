# Plays the game by itself as a host and a joined friend and checks both see the same thing.
#   .\RunTests.ps1            no pictures, normal connection
#   .\RunTests.ps1 -Map GreyRoom   tests carrying and throwing in the grey room instead
#   .\RunTests.ps1 -Lag 60    pretends the internet is slow: extra ms each way, plus some lost data
#   .\RunTests.ps1 -Packaged tests the version for friends, made by Package.ps1
#   .\RunTests.ps1 -Part 1   only half of the hotel test. Give each half its own -Port and -Tag to run them side by side.
#   .\RunTests.ps1 -Shots     small windows, saves pictures to Saved\Shots
param([switch]$Shots, [int]$Lag = 0, [int]$Port = 7777, [string]$Tag = 'test', [string]$Map = 'Hotel5', [switch]$Packaged, [int]$Part = 0)
$p = $PSScriptRoot
$bin = 'D:\Epic Games\UE_5.9\Engine\Binaries\Win64'
$loss = if ($Lag) { 2 } else { 0 }
$net = "NetEmulation.PktLag $Lag, NetEmulation.PktLoss $loss"
function Start-Copy($name, $url, $x) {
    Remove-Item "$p\Saved\Logs\${Tag}_$name.log" -ErrorAction SilentlyContinue
    if ($Shots) { $exe = "$bin\UnrealEditor.exe"; $look = "-windowed -ResX=640 -ResY=360 -WinX=$x -WinY=40 -RoomShots"; $cmds = "Scalability 0, t.MaxFPS 60, $net" }
    else { $exe = "$bin\UnrealEditor-Cmd.exe"; $look = '-nullrhi'; $cmds = "t.MaxFPS 60, $net" }
    $project = "`"$p\RoomDisservice.uproject`""
    if ($Packaged) { $exe = "$p\Packaged\Windows\RoomDisservice\Binaries\Win64\RoomDisservice.exe"; $project = '' }
    Start-Process $exe -PassThru -WindowStyle $(if ($Shots) { 'Normal' } else { 'Hidden' }) -ArgumentList "$project $url -game -RoomSelfTest -RoomPart=$Part -unattended -nosplash -noloadingscreen -nosound -Port=$Port $look -ABSLOG=`"$p\Saved\Logs\${Tag}_$name.log`" -ExecCmds=`"$cmds`""
}
$h = Start-Copy 'host' "/Game/Maps/${Map}?listen" 0
$log = "$p\Saved\Logs\${Tag}_host.log"
$end = (Get-Date).AddSeconds(420)
while (-not $h.HasExited -and (Get-Date) -lt $end -and -not ((Test-Path $log) -and (Select-String $log -Pattern 'Bringing up level for play took' -Quiet))) { Start-Sleep 1 }
$f = Start-Copy 'friend' "127.0.0.1:$Port" 660
while ((Get-Date) -lt $end -and -not $f.HasExited -and -not $h.HasExited) { Start-Sleep 1 }
# One copy gone means the other has about a minute left, at most.
$end = [DateTime]::new([math]::Min($end.Ticks, (Get-Date).AddSeconds(20).Ticks))
foreach ($q in $h, $f) { if (-not $q.WaitForExit([math]::Max(1000, ($end - (Get-Date)).TotalMilliseconds))) { "timed out"; $q.Kill() } }
$all = foreach ($n in 'host', 'friend') { Select-String "$p\Saved\Logs\${Tag}_$n.log" -Pattern 'ROOMTEST|Accessed None|Fatal error|Ensure condition|LogOutputDevice: Error|Script Stack|Network Failure' | ForEach-Object { $_.Line -replace '^\[.*?\]\[.*?\]\w+: Display: ', '' } }
"=== $Tag (lag $Lag ms each way)  passed: $(@($all -match 'PASS').Count)  failed: $(@($all -match 'FAIL').Count)  finished: $(@($all -match 'DONE').Count) of 2"
$all | Where-Object { $_ -notmatch 'PASS|DONE' }
if ($Tag -ne 'quiet') { $all | Where-Object { $_ -match 'cm' -and $_ -match 'PASS' } }
