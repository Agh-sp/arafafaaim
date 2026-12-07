# full_diag.ps1 - collect EVERYTHING about recent BSODs into one text + zip
# ASCII only (PS5.1 reads .ps1 as ANSI when there is no BOM).
$ErrorActionPreference = 'Continue'

$repo = Split-Path -Parent $PSScriptRoot
if (-not (Test-Path (Join-Path $repo 'internal'))) { $repo = (Get-Location).Path }

$outDir = Join-Path $repo 'diag_out'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$txtPath = Join-Path $repo 'faststep_diag.txt'
$lines = New-Object System.Collections.Generic.List[string]
function L([string]$s) { $script:lines.Add([string]$s) }
function Sec([string]$t) { L ''; L ('=' * 70); L ('## ' + $t); L ('=' * 70) }

L ('generated: ' + (Get-Date -Format s))
L ('repo:      ' + $repo)

# ---------------------------------------------------------------- repo state
Sec 'REPO / BUILD STATE'
try {
    $g = & git -C $repo log -1 --oneline 2>&1
    L ('git HEAD:  ' + ($g -join ' '))
    $gs = & git -C $repo status --short 2>&1
    if ($gs) { L 'git dirty:'; foreach ($x in @($gs)) { L ('  ' + $x) } }
    else { L 'git: clean' }
} catch { L ('git error: ' + $_.Exception.Message) }

foreach ($f in @('internal\kminject.exe', 'internal\d3dref9.dll', 'internal\injector.exe', 'internal\launcher.exe')) {
    $p = Join-Path $repo $f
    if (Test-Path $p) {
        $i = Get-Item $p
        L ('{0}  size={1}  mtime={2}' -f $f, $i.Length, $i.LastWriteTime.ToString('s'))
    } else { L ($f + '  MISSING') }
}

$kmin = Join-Path $repo 'internal\kminject.exe'
if (Test-Path $kmin) {
    try {
        $ascii = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($kmin))
        L ('kminject has string --no-cleanup : ' + $ascii.Contains('--no-cleanup'))
        L ('kminject has string driver-only  : ' + $ascii.Contains('driver-only'))
        L ('kminject has string INJECT NOW   : ' + $ascii.Contains('INJECT NOW'))
        L ('kminject has string /180s gate   : ' + $ascii.Contains('/180s'))
    } catch { L ('kminject string scan err: ' + $_.Exception.Message) }
}

$drv = Get-ChildItem -Path $repo -Recurse -Filter drv.sys -ErrorAction SilentlyContinue |
       Sort-Object LastWriteTime -Descending | Select-Object -First 1
if ($drv) { L ('newest drv.sys: ' + $drv.FullName + '  mtime=' + $drv.LastWriteTime.ToString('s')) }
else { L 'drv.sys NOT FOUND under repo' }

foreach ($k in @(
    (Join-Path $env:USERPROFILE 'Downloads\KDMapper-master\kdmapper\x64\Release\kdmapper_Release.exe'),
    (Join-Path $env:USERPROFILE 'Downloads\KDMapper-master\x64\Release\kdmapper_Release.exe')
)) {
    if (Test-Path $k) { $i = Get-Item $k; L ('kdmapper: ' + $k + '  mtime=' + $i.LastWriteTime.ToString('s')) }
}

# ---------------------------------------------------------------- minidumps
Sec 'MINIDUMPS  C:\Windows\Minidump (newest first)'
$dumps = @(Get-ChildItem 'C:\Windows\Minidump' -Filter *.dmp -ErrorAction SilentlyContinue |
           Sort-Object LastWriteTime -Descending)
foreach ($d in ($dumps | Select-Object -First 8)) {
    L ('{0}   {1}   {2} bytes' -f $d.Name, $d.LastWriteTime.ToString('s'), $d.Length)
}
if ($dumps.Count -eq 0) { L 'no minidumps found' }

# ------------------------------------------------- bugcheck events (params)
Sec 'BUGCHECK EVENTS from System log (message contains params)'
try {
    $ev = Get-WinEvent -FilterHashtable @{ LogName = 'System'; Id = 1001; StartTime = (Get-Date).AddDays(-3) } -MaxEvents 40 -ErrorAction Stop |
          Where-Object { $_.ProviderName -match 'SystemErrorReporting' -or $_.Message -match '(?i)bugcheck' }
    if (-not $ev) { L 'no bugcheck events in last 3 days' }
    foreach ($e in ($ev | Select-Object -First 10)) {
        L ('--- ' + $e.TimeCreated.ToString('s') + '  provider=' + $e.ProviderName)
        L ($e.Message.Trim())
    }
} catch { L ('err: ' + $_.Exception.Message) }

# ------------------------------------------------- system errors last 24h
Sec 'SYSTEM CRITICAL/ERROR events last 24h (top 30)'
try {
    $errs = Get-WinEvent -FilterHashtable @{ LogName = 'System'; Level = 1, 2; StartTime = (Get-Date).AddHours(-24) } -MaxEvents 30 -ErrorAction Stop
    foreach ($e in $errs) {
        $m = ($e.Message -replace '\s+', ' ').Trim()
        if ($m.Length -gt 300) { $m = $m.Substring(0, 300) + ' ...' }
        L ('[{0}] id={1} src={2} :: {3}' -f $e.TimeCreated.ToString('s'), $e.Id, $e.ProviderName, $m)
    }
} catch { L ('none/err: ' + $_.Exception.Message) }

# ------------------------------------------- WinDbg cdb !analyze on newest
Sec 'cdb !analyze -v  (newest dump)'
$cdb = $null
foreach ($c in @(
    'C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\cdb.exe',
    'C:\Program Files\Windows Kits\10\Debuggers\x64\cdb.exe',
    'C:\Program Files (x86)\Windows Kits\10\Debuggers\amd64\cdb.exe',
    'C:\Program Files\Windows Kits\10\Debuggers\amd64\cdb.exe'
)) { if (-not $cdb -and (Test-Path $c)) { $cdb = $c } }
if (-not $cdb) {
    $found = Get-ChildItem 'C:\Program Files (x86)\Windows Kits','C:\Program Files\Windows Kits' -Filter cdb.exe -Recurse -Depth 4 -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($found) { $cdb = $found.FullName }
}
if ($cdb -and $dumps.Count -gt 0) {
    L ('cdb: ' + $cdb)
    $newest = $dumps[0].FullName
    L ('dump: ' + $newest)
    $env:_NT_SYMBOL_PATH = 'srv*C:\symcache*https://msdl.microsoft.com/download/symbols'
    $anaPath = Join-Path $outDir 'cdb_analyze.txt'
    try {
        $psi = New-Object System.Diagnostics.ProcessStartInfo
        $psi.FileName = $cdb
        $psi.Arguments = '-z "' + $newest + '" -c "!analyze -v; q"'
        $psi.RedirectStandardOutput = $true
        $psi.RedirectStandardError = $true
        $psi.UseShellExecute = $false
        $psi.CreateNoWindow = $true
        $p = [System.Diagnostics.Process]::Start($psi)
        $outTask = $p.StandardOutput.ReadToEndAsync()
        $errTask = $p.StandardError.ReadToEndAsync()
        if (-not $p.WaitForExit(180000)) { try { $p.Kill() } catch {} }
        $out = $outTask.Result
        $err = $errTask.Result
        ($out + "`r`n" + $err) | Set-Content -Path $anaPath -Encoding UTF8
        $anaLines = @($out -split "`r?`n")
        L ('analyze lines: ' + $anaLines.Count)
        # keep the useful middle: from ANALYSIS_SESSION through STACK_TEXT region
        $start = 0
        for ($i = 0; $i -lt $anaLines.Count; $i++) {
            if ($anaLines[$i] -match 'ANALYSIS_SESSION|Bugcheck|BUGCHECK') { $start = $i; break }
        }
        $end = [Math]::Min($anaLines.Count, $start + 450)
        for ($i = $start; $i -lt $end; $i++) { L $anaLines[$i] }
    } catch { L ('cdb err: ' + $_.Exception.Message) }
} else {
    if (-not $cdb) { L 'cdb.exe not found (Windows Kits Debuggers)' }
    if ($dumps.Count -eq 0) { L 'no dump to analyze' }
}

# --------------------------------------------- BlueScreenView stab export
Sec 'BLUESCREENVIEW stab export'
$bsv = $null
$searchRoots = @()
try { $searchRoots += [Environment]::GetFolderPath('Desktop') } catch {}
$searchRoots += (Join-Path $env:USERPROFILE 'Downloads')
$searchRoots += $repo
$roots = @($searchRoots | Where-Object { $_ -and (Test-Path $_) } | Select-Object -Unique)
foreach ($r in $roots) {
    if ($bsv) { break }
    $hit = Get-ChildItem $r -Filter BlueScreenView.exe -Recurse -Depth 3 -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($hit) { $bsv = $hit.FullName }
}
if ($bsv) {
    L ('found: ' + $bsv)
    $stab = Join-Path $outDir 'bsv_stab.txt'
    if (Test-Path $stab) { Remove-Item $stab -Force -ErrorAction SilentlyContinue }
    try {
        Start-Process -FilePath $bsv -ArgumentList '/stab', ('"' + $stab + '"') -WindowStyle Minimized -Wait
    } catch { L ('bsv run err: ' + $_.Exception.Message) }
    if (Test-Path $stab) {
        L '--- bsv_stab.txt ---'
        foreach ($l in (Get-Content $stab)) { L $l }
    } else { L 'bsv export produced no file' }
} else { L 'BlueScreenView.exe not found under Desktop/Downloads/repo (depth 3)' }

# ------------------------------------------------------- kminject / kdmapper
Sec 'kminject.log (tail 250)'
$kl = Join-Path $repo 'internal\kminject.log'
if (Test-Path $kl) {
    L ('mtime: ' + (Get-Item $kl).LastWriteTime.ToString('s'))
    foreach ($l in (Get-Content $kl -Tail 250)) { L $l }
} else { L 'kminject.log missing' }

Sec 'kdmapper_out.txt (full)'
$ko = Join-Path $repo 'kdmapper_out.txt'
if (Test-Path $ko) {
    L ('mtime: ' + (Get-Item $ko).LastWriteTime.ToString('s'))
    foreach ($l in (Get-Content $ko)) { L $l }
} else { L 'kdmapper_out.txt missing' }

# ------------------------------------------------------- services / defender
Sec 'SERVICES + DEFENDER + BOOT'
foreach ($n in @('BEDaisy', 'WinDefend', 'WdFilter', 'MBAMService')) {
    try { $s = Get-Service -Name $n -ErrorAction Stop; L ('{0}: {1}' -f $n, $s.Status) }
    catch { L ($n + ': not found') }
}
try {
    $m = Get-MpComputerStatus -ErrorAction Stop
    L ('Defender RTP=' + $m.RealTimeProtectionEnabled + '  sig=' + $m.AntivirusSignatureLastUpdated)
} catch { L ('MpStatus err: ' + $_.Exception.Message) }
try {
    $os = Get-CimInstance Win32_OperatingSystem
    L ('LastBoot: ' + $os.LastBootUpTime.ToString('s'))
    L ('OS: ' + $os.Caption + '  build ' + $os.BuildNumber)
} catch { L ('os err: ' + $_.Exception.Message) }
try {
    $cc = Get-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Control\CrashControl' -ErrorAction Stop
    L ('CrashControl CrashDumpEnabled=' + $cc.CrashDumpEnabled)
} catch {}

# ------------------------------------------------------ running kernel drivers
Sec 'RUNNING KERNEL DRIVERS (name - path)'
try {
    $kd = Get-CimInstance Win32_SystemDriver -ErrorAction Stop | Where-Object { $_.State -eq 'Running' } | Sort-Object Name
    foreach ($d in $kd) { L ($d.Name + ' - ' + $d.PathName) }
} catch { L ('err: ' + $_.Exception.Message) }

# ------------------------------------------------------------------ hotfixes
Sec 'RECENT HOTFIXES (last 5)'
try {
    $hf = Get-HotFix -ErrorAction Stop | Where-Object { $_.InstalledOn } | Sort-Object InstalledOn -Descending | Select-Object -First 5
    foreach ($h in $hf) { L ($h.HotFixID + '  ' + $h.InstalledOn) }
} catch { L ('err: ' + $_.Exception.Message) }

# ------------------------------------------------------------------- write it
Sec 'END'
$lines | Set-Content -Path $txtPath -Encoding UTF8
Write-Host ''
Write-Host ('TEXT REPORT: ' + $txtPath) -ForegroundColor Cyan

# zip: text + log + kdmapper + bsv + analyze + 2 newest dumps
$stamp = Get-Date -Format 'yyyyMMdd_HHmmss'
$zipPath = Join-Path ([Environment]::GetFolderPath('Desktop')) ('faststep_full_diag_' + $stamp + '.zip')
$pack = @()
$pack += $txtPath
if (Test-Path $kl) { $pack += $kl }
if (Test-Path $ko) { $pack += $ko }
$stabP = Join-Path $outDir 'bsv_stab.txt'
if (Test-Path $stabP) { $pack += $stabP }
$anaP = Join-Path $outDir 'cdb_analyze.txt'
if (Test-Path $anaP) { $pack += $anaP }
foreach ($d in ($dumps | Select-Object -First 2)) { $pack += $d.FullName }
$pack = @($pack | Where-Object { $_ -and (Test-Path $_) } | Select-Object -Unique)
try {
    Compress-Archive -Path $pack -DestinationPath $zipPath -Force -ErrorAction Stop
    Write-Host ('ZIP (attach if chat allows): ' + $zipPath) -ForegroundColor Cyan
} catch { Write-Host ('zip error: ' + $_.Exception.Message) -ForegroundColor Yellow }

Write-Host ''
Write-Host 'NEXT: open faststep_diag.txt, select ALL, copy, paste it in the chat.' -ForegroundColor Yellow
