# fix_bsod.ps1 - one-shot BSOD repair / verify / diagnostics for Fast Step
# modes:
#   fix.bat         -> repair: rebuild kdmapper/kminject/drv, verify, harden env
#   fix.bat test    -> pre-flight checks + session log window, then stock #56 runbook
#   fix.bat diag    -> package minidump + logs into a zip on the Desktop
param([ValidateSet("fix","test","diag")][string]$Mode = "fix")

$Repo      = Split-Path $PSScriptRoot -Parent
$KdmRoot   = "C:\Users\Aftab shargh\Downloads\KDMapper-master"
$KdmSln    = Join-Path $KdmRoot "kdmapper.sln"
$MsBuild   = "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe"
$Game      = "F:\Zula\Game\zula.exe"
$Marker    = Join-Path $env:PUBLIC "faststep_fix_marker.txt"
$TestMark  = Join-Path $env:PUBLIC "faststep_test_started.txt"
$SessionLog = "C:\Users\Public\faststep_session.txt"
$KminLog    = Join-Path $env:LOCALAPPDATA "faststep\kminject.log"
$KminExe    = Join-Path $Repo "internal\kminject.exe"
$LogScript  = Join-Path $Repo "internal\faststep_log.ps1"
$Targets = @(
    (Join-Path $KdmRoot "x64\Release\kdmapper_Release.exe"),
    (Join-Path $KdmRoot "kdmapper\x64\Release\kdmapper_Release.exe")
)

function W([string]$m, [string]$c = "White") { Write-Host $m -ForegroundColor $c }
function OK([string]$m)   { W "[OK]   $m" Green }
function WARN([string]$m) { W "[WARN] $m" Yellow }
function BAD([string]$m)  { W "[FAIL] $m" Red }
function STEP([string]$m) { W ""; W "=== $m ===" Cyan }

function Test-ExeString([string]$path, [string]$needle) {
    if (-not (Test-Path -LiteralPath $path)) { return $false }
    try {
        $bytes  = [IO.File]::ReadAllBytes($path)
        $ascii  = [Text.Encoding]::ASCII.GetString($bytes)
        $uni    = [Text.Encoding]::Unicode.GetString($bytes)
        return ($ascii.Contains($needle) -or $uni.Contains($needle))
    } catch { return $false }
}

# drv path without any non-ASCII literal in THIS file (PS5.1 reads no-BOM
# scripts as ANSI) - resolved at runtime from the directory that has the build
function Get-DrvArg {
    $d = Get-ChildItem -LiteralPath $Repo -Directory -ErrorAction SilentlyContinue |
         Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName "x64\Release\drv.sys") } |
         Select-Object -First 1
    if ($d) { return (".\" + $d.Name + "\x64\Release\drv.sys") }
    return ".\<repo-dir>\x64\Release\drv.sys"
}

function Get-NewDumps {
    # fresh = dumps newer than the newest marker; with no marker yet, last 24h
    $cutoff = (Get-Date).AddHours(-24)
    foreach ($m in @($Marker, $TestMark)) {
        if (Test-Path $m) {
            $t = (Get-Item $m).LastWriteTime
            if ($t -gt $cutoff) { $cutoff = $t }
        }
    }
    $all = @(Get-ChildItem "C:\Windows\Minidump\*.dmp" -ErrorAction SilentlyContinue |
             Sort-Object LastWriteTime -Descending)
    $fresh = @($all | Where-Object { $_.LastWriteTime -gt $cutoff })
    $newest = $null
    if ($all.Count -gt 0) { $newest = $all[0] }
    return @{ Fresh = $fresh; Newest = $newest; All = $all; Cutoff = $cutoff }
}

function Invoke-Diag {
    STEP "DIAGNOSTICS packaging"
    $stamp   = Get-Date -Format "yyyyMMdd_HHmmss"
    $stage   = Join-Path $env:PUBLIC "faststep_diag_$stamp"
    New-Item -ItemType Directory -Path $stage -Force | Out-Null

    $d = Get-NewDumps
    $pick = @($d.Fresh | Select-Object -First 3)
    if ($pick.Count -eq 0 -and $d.Newest) { $pick = @($d.Newest) }
    foreach ($f in $pick) {
        Copy-Item -LiteralPath $f.FullName -Destination $stage -Force -ErrorAction SilentlyContinue
        W ("       dump: {0}  ({1})" -f $f.Name, $f.LastWriteTime) Yellow
    }
    # #127: دامپ‌های usermode (کرش خودِ بازی) — کرشِ zula.exe اصلاً kernel Minidump نمی‌سازد
    $um = @()
    $um += Get-ChildItem (Join-Path $env:LOCALAPPDATA "CrashDumps\*.dmp") -ErrorAction SilentlyContinue
    $um += Get-ChildItem (Join-Path $env:TEMP "zula_crash_*.dmp") -ErrorAction SilentlyContinue
    foreach ($f in ($um | Sort-Object LastWriteTime -Descending | Select-Object -First 3)) {
        Copy-Item -LiteralPath $f.FullName -Destination $stage -Force -ErrorAction SilentlyContinue
        W ("       usermode dump: {0}  ({1})" -f $f.Name, $f.LastWriteTime) Yellow
    }
    if (Test-Path $KminLog)    { Copy-Item $KminLog    $stage -Force }
    if (Test-Path $SessionLog) { Copy-Item $SessionLog $stage -Force }
    if (Test-Path $TestMark)   { Copy-Item $TestMark   $stage -Force }
    if (Test-Path $Marker)     { Copy-Item $Marker     $stage -Force }

    $info = @()
    $info += "time: $(Get-Date -Format s)"
    $info += "repo: $Repo"
    try { $info += "git HEAD: $(git -C $Repo rev-parse --short HEAD 2>$null)" } catch {}
    try {
        $cs = Get-MpComputerStatus
        $info += "defender platform: $($cs.AMServiceVersion)"
        $info += "defender sig:      $($cs.AntivirusSignatureVersion)"
        $info += "defender mode:     $($cs.AMRunningMode)"
        $info += "RTP enabled:       $($cs.RealTimeProtectionEnabled)"
    } catch { $info += "defender status: $($_.Exception.Message)" }
    try {
        $be = Get-Service BEDaisy -ErrorAction Stop
        $info += "BEDaisy: $($be.Status)"
    } catch { $info += "BEDaisy: not found" }
    $info += "kdmapper has --no-cleanup string (False=banned, OK): $(Test-ExeString $Targets[0] 'no-cleanup')"
    $info += "kminject runs kdmapper with --copy-header (C6: headers kept)"
    $info += ""
    $info += "BlueScreenView: Options -> Lower Pane Mode -> Blue Screen Analysis (screenshot the stack)"
    $info | Out-File (Join-Path $stage "status.txt") -Encoding UTF8

    $zip = Join-Path ([Environment]::GetFolderPath('Desktop')) "faststep_bsod_diag_$stamp.zip"
    try {
        Compress-Archive -Path (Join-Path $stage "*") -DestinationPath $zip -Force
        OK "diagnostics zip: $zip"
        W "       Send this zip + the BlueScreenView stack screenshot." Green
    } catch {
        BAD "zip failed: $($_.Exception.Message)"
        W "       Raw folder: $stage"
    }
}

# ------------------------------------------------------------------ MODE: fix
if ($Mode -eq "fix") {
    W ""
    W "############ FAST STEP - BSOD REPAIR ############" Cyan
    W "repo: $Repo"

    STEP "0) fresh-crash check (package evidence first if there is a new dump)"
    $d = Get-NewDumps
    if ($d.Newest) {
        W ("       newest dump: {0}  ({1})" -f $d.Newest.Name, $d.Newest.LastWriteTime) Yellow
    }
    if ($d.Fresh.Count -gt 0) {
        WARN "$($d.Fresh.Count) NEW dump(s) since last run -> packaging now"
        Invoke-Diag
    } else {
        OK "no new dumps since last marker"
    }

    STEP "1) git pull"
    try {
        $out = git -C $Repo pull origin main 2>&1
        $out | ForEach-Object { W "       $_" }
        OK "repo updated"
    } catch { WARN "git pull failed - continuing with local files" }

    STEP "2) kdmapper source (headers kept BY DEFAULT; --no-cleanup removed/banned)"
    if (-not (Test-Path $KdmSln)) { BAD "kdmapper not found: $KdmSln"; exit 1 }
    try {
        $global:LASTEXITCODE = 0
        & (Join-Path $Repo "tools\patch_kdmapper.ps1")
        if ($LASTEXITCODE -ne 0) { throw "patch script exit code $LASTEXITCODE" }
        OK "patch script finished"
    } catch {
        BAD "patch failed: $($_.Exception.Message)"
        W "       Fix the message above, run fix.bat again."
        exit 1
    }

    STEP "3) build kdmapper (Release x64, toolset v145)"
    & $MsBuild $KdmSln /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v145 /nologo /v:m
    if ($LASTEXITCODE -ne 0) { BAD "kdmapper build FAILED (see MSBuild output above)"; exit 1 }
    OK "kdmapper built"

    STEP "4) copy fresh exe over BOTH runtime locations"
    $src = Get-ChildItem -Path $KdmRoot -Recurse -Include "kdmapper*.exe" -ErrorAction SilentlyContinue |
           Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if (-not $src) { BAD "no built kdmapper exe found under $KdmRoot"; exit 1 }
    W "       source: $($src.FullName)  ($($src.LastWriteTime))"
    foreach ($t in $Targets) {
        $dir = Split-Path $t -Parent
        if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Path $dir -Force | Out-Null }
        if ($src.FullName -ieq $t) { OK "already in place: $t"; continue }
        try {
            Copy-Item -LiteralPath $src.FullName -Destination $t -Force
            OK "copied -> $t"
        } catch { BAD "copy failed -> $t : $($_.Exception.Message)" }
    }

    STEP "5) VERIFY kdmapper exe (headers kept by default; --no-cleanup absent)"
    $kdmOk = $false
    foreach ($t in $Targets) {
        if ((Test-ExeString $t "no-header") -and -not (Test-ExeString $t "no-cleanup")) { $kdmOk = $true }
    }
    if ($kdmOk) { OK "kdmapper exe fresh: headers kept by default (patch v3); --no-cleanup absent" }
    else {
        BAD "kdmapper exe looks wrong (missing 'no-header' default, or still has --no-cleanup)"
        W "       Re-run fix.bat; if it persists, check steps 2-3 output."
        exit 1
    }

    STEP "6) build kminject (passes --copy-header - C6)"
    $buildBat = Join-Path $Repo "internal\build_internal.bat"
    & $buildBat
    if ($LASTEXITCODE -ne 0) {
        BAD "internal build FAILED (exit code $LASTEXITCODE); existing outputs may be stale"
        exit 1
    }
    $dll = Join-Path $Repo "internal\d3dref9.dll"
    if (-not (Test-Path -LiteralPath $dll -PathType Leaf)) { BAD "d3dref9.dll not produced"; exit 1 }
    if (-not (Test-Path -LiteralPath $KminExe -PathType Leaf)) { BAD "kminject.exe not produced"; exit 1 }
    OK "internal build completed: $dll and $KminExe"

    STEP "7) rebuild kernel driver (drv.sys)"
    $drvProj = Get-ChildItem -Path $Repo -Filter "drv.vcxproj" -Recurse -ErrorAction SilentlyContinue |
               Select-Object -First 1
    if ($drvProj) {
        & $MsBuild $drvProj.FullName /p:Configuration=Release /p:Platform=x64 /nologo /v:m
        if ($LASTEXITCODE -eq 0) { OK "drv.sys built: $($drvProj.DirectoryName)" }
        else { WARN "drv build FAILED - continuing (previous drv.sys stays)" }
    } else { WARN "drv.vcxproj not found - skipped" }

    STEP "8) environment hardening"
    try {
        Add-MpPreference -ExclusionPath @($Repo, $KdmRoot) -ErrorAction Stop
        Add-MpPreference -ExclusionProcess @("kminject.exe", "kdmapper_Release.exe", "zula.exe") -ErrorAction Stop
        OK "Defender exclusions added (repo + kdmapper + processes)"
    } catch { WARN "Defender exclusions failed: $($_.Exception.Message)" }
    try {
        $cs = Get-MpComputerStatus
        W ("       defender platform: {0}   sig: {1}" -f $cs.AMServiceVersion, $cs.AntivirusSignatureVersion) Yellow
    } catch {}
    try {
        $be = Get-Service BEDaisy -ErrorAction Stop
        if ($be.Status -eq "Running") {
            W "" 
            BAD "BEDaisy (BattlEye) is RUNNING - kdmapper will get 0xc0000022"
            W "       Fix: close game + launcher (or reboot), then kdmapper BEFORE the game - see NEXT STEPS." Yellow
        } else { OK "BEDaisy not running" }
    } catch { OK "BEDaisy not installed/visible" }

    STEP "9) write marker"
    (Get-Date -Format s) | Out-File $Marker -Encoding ascii
    OK "marker: $Marker"

    W ""
    $drvArg = Get-DrvArg
    W "############ NEXT STEPS (stock #56 order - reboot NOT needed while BEDaisy is stopped) ############" Cyan
    W "  1. game CLOSED + this PowerShell as Administrator, at the repo root - kdmapper FIRST:"
    W "       & `"C:\Users\Aftab shargh\Downloads\KDMapper-master\kdmapper\x64\Release\kdmapper_Release.exe`" `"$drvArg`" --copy-header *> .\kdmapper_out.txt"
    W "       checkpoint:  Get-Content .\kdmapper_out.txt -Tail 25   -> 'success' + NO 'Skipped' line"
    W "  2. start the game and wait for the FULL MENU:"
    W "       & `"$Game`""
    W "  3. inject:"
    W "       .\internal\kminject.exe"
    W "       checkpoints: [1/7] driver: loaded  ->  [7/7] DONE"
    W "  4. in-game key: INSERT (Fast Step menu)"
    W "  5. kdmapper runs with --copy-header ONLY (keeps headers for unwind - C6) - no 'cleanup DISABLED'"
    W "  6. if it blue-screens:  .\full_diag.bat  -> paste faststep_diag.txt (+ the diag zip)"
    W ""
}

# ----------------------------------------------------------------- MODE: test
if ($Mode -eq "test") {
    W ""
    W "############ FAST STEP - TEST RUN ############" Cyan

    $gameProc = Get-Process zula -ErrorAction SilentlyContinue
    if ($gameProc) { BAD "zula.exe is RUNNING - close the game first"; exit 1 }
    OK "game is closed"

    $km = $Targets | Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
    if (-not $km) { BAD "kdmapper_Release.exe not found - run 'fix.bat' first"; exit 1 }
    if (-not (Test-Path -LiteralPath $KminExe)) { BAD "kminject.exe missing - run 'fix.bat' first"; exit 1 }
    OK "kdmapper present (kminject passes --copy-header - headers stay)"
    OK "kminject present (stock #56 invocation)"

    try {
        $be = Get-Service BEDaisy -ErrorAction Stop
        if ($be.Status -eq "Running") { WARN "BEDaisy RUNNING - map may fail with 0xc0000022. Reboot first!" }
    } catch {}

    if (-not (Test-Path $LogScript)) { BAD "missing: $LogScript"; exit 1 }

    (Get-Date -Format s) | Out-File $TestMark -Encoding ascii
    Start-Process -FilePath "powershell.exe" -ArgumentList @("-NoProfile", "-ExecutionPolicy", "Bypass", "-File", $LogScript) -WorkingDirectory $Repo
    OK "session log window opened: $LogScript"

    W ""
    $drvArg = Get-DrvArg
    W "############ NOW (stock #56 order) ############" Cyan
    W "  1. kdmapper FIRST (Admin shell, game closed):"
    W "       & `"C:\Users\Aftab shargh\Downloads\KDMapper-master\kdmapper\x64\Release\kdmapper_Release.exe`" `"$drvArg`" --copy-header *> .\kdmapper_out.txt"
    W "       checkpoint: 'success' in kdmapper_out.txt (NO 'Skipped' and NO 'cleanup DISABLED' lines)"
    W "  2. start the game -> wait for FULL MENU:"
    W "       & `"$Game`""
    W "  3. .\internal\kminject.exe   -> [1/7] driver: loaded  ->  [7/7] DONE"
    W "  4. in-game: INSERT"
    W "  5. if it blue-screens:  .\full_diag.bat  -> paste faststep_diag.txt"
    W ""
}

# ----------------------------------------------------------------- MODE: diag
if ($Mode -eq "diag") {
    Invoke-Diag
}
