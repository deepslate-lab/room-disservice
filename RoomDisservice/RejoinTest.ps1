# A friend's game dies without saying goodbye, and they join again. Uses the packaged game with robot players, no windows.
param([int]$Away = 35)
$p = $PSScriptRoot
function Start-Bot($tag, $url) {
    $log = "$p\Saved\Logs\rejoin_$tag.log"; Remove-Item $log -ErrorAction SilentlyContinue
    Start-Process "$p\Packaged\Windows\RoomDisservice\Binaries\Win64\RoomDisservice.exe" -PassThru -WindowStyle Hidden -ArgumentList "$url -game -RoomBot -RoomNoSave -nullrhi -nosound -unattended -nosplash -noloadingscreen -Port=7796 -ABSLOG=`"$log`" -ExecCmds=`"t.MaxFPS 30`""
}
$hotel = Start-Bot 'host' '/Game/Maps/Hotel5?listen'; Start-Sleep 12
$first = Start-Bot 'first' '127.0.0.1:7796'; Start-Sleep 25; $first.Kill()
Start-Sleep $Away
$again = Start-Bot 'again' '127.0.0.1:7796'; Start-Sleep 30
foreach ($g in $again, $hotel) { if ($g.HasExited) { "a copy ENDED EARLY, code $($g.ExitCode)" } else { $g.Kill() } }
foreach ($t in 'host', 'first', 'again') { "$t : " + ((Select-String "$p\Saved\Logs\rejoin_$t.log" -Pattern 'BOT ' | Select-Object -Last 1).Line -replace '^.*?BOT ', '') }
"problems: " + @(Select-String "$p\Saved\Logs\rejoin_host.log", "$p\Saved\Logs\rejoin_again.log" -Pattern 'Fatal|Ensure condition|Accessed None|Script Stack').Count
