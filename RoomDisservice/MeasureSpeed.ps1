# Runs one normal copy of the game for about a minute and reports its speed. Only closes the copy it started.
param([int]$Quality = 2, [int]$ResX = 1280, [int]$ResY = 720, [string]$Map = 'Hotel5', [int]$Seconds = 25, [string]$Extra = "", [int]$Busy = 0, [switch]$Lobby)
$p = $PSScriptRoot; $log = "$p\Saved\Logs\speed.log"; $t0 = Get-Date
Remove-Item $log -ErrorAction SilentlyContinue
$q = Start-Process 'D:\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe' -PassThru -ArgumentList "`"$p\RoomDisservice.uproject`" /Game/Maps/${Map}?listen -game -RoomNoSave $(if (-not $Lobby) { "-RoomSkipLobby" }) $(if ($Busy) { "-RoomBusy=$Busy" }) -nosound -windowed -ResX=$ResX -ResY=$ResY -WinX=0 -WinY=40 -nosplash -noloadingscreen -ABSLOG=`"$log`" -csvCaptureFrames=20000 -ExecCmds=`"Scalability $Quality, t.MaxFPS 0, r.VSync 0$(if ($Extra) { ", $Extra" })`""
while (-not $q.HasExited -and ((Get-Date) - $t0).TotalSeconds -lt 120 -and -not ((Test-Path $log) -and (Select-String $log -Pattern 'Bringing up level for play took' -Quiet))) { Start-Sleep 1 }
"ready after $([int]((Get-Date) - $t0).TotalSeconds)s"
Start-Sleep ($Seconds + 10)
$q.Refresh(); "memory used $([math]::Round($q.WorkingSet64 / 1GB, 1)) GB, free $([math]::Round((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1MB, 1)) GB"
[void]$q.CloseMainWindow(); if (-not $q.WaitForExit(30000)) { $q.Kill(); 'had to force-stop it' }
$csv = Get-ChildItem "$p\Saved\Profiling\CSV", "$env:LOCALAPPDATA\UnrealEngine\5.9\Saved\Profiling\CSV" -Filter *.csv -ErrorAction SilentlyContinue | Where-Object LastWriteTime -gt $t0 | Sort-Object LastWriteTime | Select-Object -Last 1
if (-not $csv) { 'no speed recording found'; return }
python -c @'
import csv, sys
csv.field_size_limit(10**9)
rows = list(csv.reader(open(sys.argv[1], encoding='utf-8', errors='replace')))
# The game may write the full list of columns again at the end.
h = max((r for r in rows if 'FrameTime' in r), key=len)
def col(n):
    i = h.index(n); out = []
    for r in rows[1:]:
        try: out.append(float(r[i]))
        except Exception: pass
    return out
ft = col('FrameTime')
# Only the last part, after loading has settled.
keep, total = 0, 0
for v in reversed(ft):
    total += v; keep += 1
    if total > float(sys.argv[2]) * 1000: break
ft = sorted(ft[-keep:])
pick = lambda q: 1000 / ft[min(len(ft) - 1, int(q * len(ft)))]
print('typical %.0f fps, slowest 5%% %.0f fps, slowest 1%% %.0f fps, frames %d' % (pick(.5), pick(.95), pick(.99), len(ft)))
for n in ('GameThreadTime', 'RenderThreadTime', 'GPUTime'):
    if n in h:
        c = sorted(col(n)[-keep:]); print(n, 'typical %.1f ms' % c[len(c) // 2])
'@ $csv.FullName $Seconds
Select-String $log -Pattern 'GameInput|Fatal error|Error:' | Select-Object -First 12 | ForEach-Object { $_.Line.Substring(0, [math]::Min(220, $_.Line.Length)) }
