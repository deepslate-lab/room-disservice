# Do settings survive closing the game? Puts the player's own settings file back afterwards.
$p = $PSScriptRoot; $file = "$p\Saved\Config\WindowsEditor\GameUserSettings.ini"; $had = Test-Path $file
if ($had) { Copy-Item $file "$file.keep" -Force }
foreach ($n in 2, 1, 2) {
    $log = "$p\Saved\Logs\settings.log"; Remove-Item $log -ErrorAction SilentlyContinue
    $g = Start-Process 'D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' -PassThru -WindowStyle Hidden -ArgumentList "`"$p\RoomDisservice.uproject`" /Game/Maps/GreyRoom -game -RoomSettings=$n -RoomNoSave -nullrhi -nosound -unattended -nosplash -noloadingscreen -ABSLOG=`"$log`""
    $end = (Get-Date).AddSeconds(80)
    while ((Get-Date) -lt $end -and -not ((Test-Path $log) -and (Select-String $log -Pattern 'SETTINGS \d' -Quiet))) { Start-Sleep 1 }
    Start-Sleep 2; if (-not $g.HasExited) { $g.Kill(); $g.WaitForExit() }
    (Select-String $log -Pattern 'SETTINGS \d' | Select-Object -First 1).Line -replace '^.*Display: ', ''
}
Get-ChildItem "$p\Saved\Config" -Recurse -Filter GameUserSettings.ini | ForEach-Object { "$($_.FullName)  $($_.LastWriteTime)" }
if ($had) { Move-Item "$file.keep" $file -Force; 'own settings put back' } elseif (Test-Path $file) { Remove-Item $file; 'test settings removed' }
