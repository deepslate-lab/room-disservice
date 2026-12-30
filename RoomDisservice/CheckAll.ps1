# Runs every automatic check on the packaged game, side by side. Needs about 3.5 GB of free memory.
$p = $PSScriptRoot; $t0 = Get-Date
$free = (Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1MB
$jobs = [ordered]@{
    'hotel, first half'  = "& '$p\RunTests.ps1' -Packaged -Part 1 -Tag pack1 -Port 7777"
    'hotel, second half' = "& '$p\RunTests.ps1' -Packaged -Part 2 -Tag pack2 -Port 7787 -Lag 60"
    'version 4'          = "& '$p\RunTests.ps1' -Packaged -Part 3 -Tag pack3 -Port 7807"
    'version 5'          = "& '$p\RunTests.ps1' -Packaged -Part 4 -Tag pack4 -Port 7817"
    'grey room'          = "& '$p\RunTests.ps1' -Packaged -Map GreyRoom -Tag packgrey -Port 7797"
    'title screen'       = "& '$p\TitleTest.ps1' -Packaged"
    'walking tour, half 1' = "& '$p\TourTest.ps1' -Packaged -Walk -Half 1"
    'walking tour, half 2' = "& '$p\TourTest.ps1' -Packaged -Walk -Half 2"
}
"free memory $([math]::Round($free, 1)) GB"
$running = foreach ($name in $jobs.Keys) {
    $out = "$p\Saved\Logs\check_$($name -replace '\W', '').txt"
    $q = Start-Process pwsh -PassThru -WindowStyle Hidden -RedirectStandardOutput $out -ArgumentList "-NoProfile -Command `"$($jobs[$name])`""
    [pscustomobject]@{ Name = $name; Process = $q; Out = $out }
    # Too little memory for all at once: finish this one first.
    if ($free -lt 3.5) { $q.WaitForExit() }
}
foreach ($r in $running) {
    $r.Process.WaitForExit()
    "--- $($r.Name)"
    Get-Content $r.Out | Where-Object { $_ -match 'passed:|PASS Host|FAIL|FAIL|STUCK|TOUR DONE|Fatal|Ensure|timed out' }
}
"all done in $([int]((Get-Date) - $t0).TotalSeconds) s"
